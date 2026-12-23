// ----------------------------------------------------------------------------
//      threads.cxx
//
// Copyright (C) 2014
//              Stelios Bounanos, M0GLD
//              David Freese, W1HKJ
//
// This file is part of fldigi.
//
// fldigi is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 3 of the License, or
// (at your option) any later version.
//
// fldigi is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
// ----------------------------------------------------------------------------

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <time.h>
#include <chrono>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>

#include "threads.h"
#include "util.h"
#include "support.h"

/// This ensures that a mutex is always unlocked when leaving a function or block.

extern std::string RigHomeDir;

extern pthread_mutex_t mutex_replystr;
extern pthread_mutex_t command_mutex;
extern pthread_mutex_t mutex_xio;
extern pthread_mutex_t debug_mutex;
extern pthread_mutex_t mutex_rcv_socket;
extern pthread_mutex_t mutex_trace;

namespace {

using owner_clock = std::chrono::steady_clock;

// Ordinary CAT contention gets a fresh inactivity interval when the owner
// makes progress. Bound the total wait even if an owner keeps retrying.
const auto xio_inactivity_limit = std::chrono::milliseconds(1000);
const auto xio_wait_limit = std::chrono::milliseconds(5000);

struct lock_owner {
	std::thread::id thread;
	owner_clock::time_point acquired;
	owner_clock::time_point last_activity;
	char context[256];
};

// Never trace, sleep or perform CAT I/O while holding this mutex.
// Target mutex acquisition under it must remain nonblocking.
std::mutex owner_mutex;
std::map<pthread_mutex_t*, lock_owner> owners;

int tracked_trylock(pthread_mutex_t* mutex, const std::string& how,
	lock_owner* busy_owner)
{
	std::lock_guard<std::mutex> lock(owner_mutex);
	int result = pthread_mutex_trylock(mutex);
	if (result == 0) {
		lock_owner owner;
		owner.thread = std::this_thread::get_id();
		owner.acquired = owner_clock::now();
		owner.last_activity = owner.acquired;
		snprintf(owner.context, sizeof(owner.context), "%s", how.c_str());
		try {
			owners[mutex] = owner;
		} catch (...) {
			// Diagnostics must not prevent a successful acquisition.
			owners.erase(mutex);
		}
	} else if (result == EBUSY && busy_owner) {
		// Snapshot the owner under the same lock as the failed acquisition.
		auto it = owners.find(mutex);
		if (it != owners.end())
			*busy_owner = it->second;
	}
	return result;
}

void tracked_unlock(pthread_mutex_t* mutex)
{
	std::lock_guard<std::mutex> lock(owner_mutex);
	if (pthread_mutex_unlock(mutex) == 0) {
		owners.erase(mutex);
	}
}

std::string owner_report(pthread_mutex_t* mutex)
{
	lock_owner owner;
	bool found = false;
	bool available = false;
	owner_clock::time_point observed;
	{
		std::unique_lock<std::mutex> lock(owner_mutex, std::try_to_lock);
		available = lock.owns_lock();
		if (available) {
			auto it = owners.find(mutex);
			if (it != owners.end()) {
				owner = it->second;
				observed = owner_clock::now();
				found = true;
			}
		}
	}

	std::ostringstream out;
	out << "LOCK OWNER: requester=" << std::this_thread::get_id();
	if (!available) {
		out << ", registry busy; owner unknown";
	} else if (!found) {
		out << ", no tracked owner at snapshot";
	} else {
		const auto held = std::chrono::duration_cast<
			std::chrono::milliseconds>(observed - owner.acquired).count();
		const auto idle = std::chrono::duration_cast<
			std::chrono::milliseconds>(observed - owner.last_activity).count();
		out << ", owner=" << owner.thread
			<< ", context=[ " << owner.context << " ]"
			<< ", held=" << held << " msec"
			<< ", inactive=" << idle << " msec"
			<< ", same thread="
			<< (owner.thread == std::this_thread::get_id() ? "YES" : "NO");
	}
	return out.str();
}

// Write independently of the application tracing subsystem.
void persist_lock_failure(const char* failure, const char* owner)
{
	const std::string path = RigHomeDir + "fatal_lock.log";
	FILE* file = fopen(path.c_str(), "a");
	if (!file) {
		fprintf(stderr, "Cannot open %s: %s\n", path.c_str(),
			strerror(errno));
		return;
	}

	const time_t now = time(NULL);
	struct tm utc;
	char stamp[40] = "UTC time unavailable";
#ifdef _WIN32
	if (gmtime_s(&utc, &now) == 0) {
#else
	if (gmtime_r(&now, &utc) != NULL) {
#endif
		strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S UTC", &utc);
	}

	const int written = fprintf(file, "%s\n%s\n%s\n\n",
		stamp, failure, owner);
	const int flushed = fflush(file);
	const int closed = fclose(file);
	if (written < 0 || flushed != 0 || closed != 0) {
		fprintf(stderr, "Cannot complete write to %s\n", path.c_str());
	}
}

} // namespace

void note_xio_activity()
{
	std::lock_guard<std::mutex> lock(owner_mutex);
	auto it = owners.find(&mutex_xio);
	if (it != owners.end() &&
		it->second.thread == std::this_thread::get_id()) {
		it->second.last_activity = owner_clock::now();
	}
}

guard_lock::guard_lock(pthread_mutex_t* m, std::string h, long tout) : mutex(m) {

	how.clear();
	how = h;
	time_out = tout;
	start_time = zmsec();
	int result = EBUSY;
	const bool cat = (mutex == &mutex_xio);
	const auto wait_start = owner_clock::now();
	auto last_progress = wait_start;
	const char* reason = "acquisition timeout";
	for (int i = 0; ; i++) {
		lock_owner busy_owner{};
		result = tracked_trylock(mutex, how, cat ? &busy_owner : nullptr);
		if (result == 0) {
			std::string szlock = name(mutex);
			szlock.append(" try lock ");
			if (!h.empty()) {
				how = h;
				szlock.append(", ").append(how);
			}
			lock_trace(1, szlock.c_str());
			return;
		}
		if (result != EBUSY) {
			reason = "mutex error";
			break;
		}
		if (cat) {
			if (busy_owner.thread == std::this_thread::get_id()) {
				reason = "recursive CAT lock";
				result = EDEADLK;
				break;
			}
			const auto now = owner_clock::now();
			if (now - wait_start >= xio_wait_limit) {
				reason = "CAT maximum wait";
				break;
			}
			if (busy_owner.last_activity > last_progress)
				last_progress = busy_owner.last_activity;
			if (now - last_progress >= xio_inactivity_limit) {
				reason = "CAT inactivity timeout";
				break;
			}
		} else if (i >= 999) {
			// Keep the original policy for every other mutex.
			MilliSleep(1);
			break;
		}
		MilliSleep(1);
	}

	// Failure is unrecoverable: protected code must never run unlocked.
	char szlock[512];
	long elapsed = zmsec() - start_time;
	snprintf(szlock, sizeof(szlock),
		"FATAL: lock FAILED %s [ %s ], waited %ld msec, "
		"pthread error %d (%s); %s",
		name(mutex), how.c_str(), elapsed, result, strerror(result), reason);
	const std::string owner = owner_report(mutex);
	persist_lock_failure(szlock, owner.c_str());
	fprintf(stderr, "%s\n%s\n", szlock, owner.c_str());
	fflush(stderr);
	failure_trace(1, szlock);
	failure_trace(1, owner.c_str());
	exit(EXIT_FAILURE);

}

guard_lock::~guard_lock(void) {

	char szlock[200];
	long now = zmsec();
	snprintf(szlock, sizeof(szlock), "%s locked for %lu msec", name(mutex), (now - start_time));
	lock_trace(1, szlock);

	if (now - start_time > time_out) {
		snprintf(szlock, sizeof(szlock), "%s [ %s ] LOCK TIME: %lu", name(mutex), how.c_str(), (now - start_time));
		failure_trace(1, szlock);
	}

	tracked_unlock(mutex);
}

const char * guard_lock::name(pthread_mutex_t *m) {
	if (m == &mutex_replystr) return "mutex_replystr";
	if (m == &command_mutex) return "command_mutex";
	if (m == &mutex_replystr) return "mutex_replystr";
	if (m == &mutex_xio) return "mutex_xio";
	if (m == &mutex_xcvr_state) return "mutex_xcvr_state";
	if (m == &debug_mutex) return "debug_mutex";
	if (m == &mutex_rcv_socket) return "mutex_rcv_socket";
	if (m == &mutex_srvc_reqs) return "mutex_service_requests";
	if (m == &mutex_trace) return "mutex_trace";
	return "";
}

#ifndef __WIN_32_

int nano_sleep(const struct timespec *req, struct timespec *rem)
{
	return nanosleep(req, rem);
}

#else

int nano_sleep(const struct timespec *req, struct timespec *rem)
{
	if (unlikely(req->tv_nsec < 0 || req->tv_nsec < 0L || req->tv_nsec > 999999999L)) {
		errno = EINVAL;
		return -1;
	}
	Sleep(req->tv_sec * 1000 + req->tv_nsec / 1000000L);
	if (unlikely(rem)) {
		rem->tv_sec = 0;
		rem->tv_nsec = 0L;
	}
	return 0;
}

#endif
