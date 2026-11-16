// ----------------------------------------------------------------------------
// Lightweight transceiver registry lookup interface.
//
// This header deliberately does not include rigs.h or any concrete
// transceiver class headers.
// ----------------------------------------------------------------------------

#ifndef RIG_LOOKUP_H
#define RIG_LOOKUP_H

#include <cstddef>
#include <string>

const std::string& rig_name_at(std::size_t index);
bool rig_is(const std::string& name, std::size_t index);


class rigbase;

rigbase *rig_find(const std::string& name);
rigbase *rig_find_symbol(const char *symbol);
const std::string *rig_model_name(const char *symbol);
bool rig_name_is_model(const std::string& name, const char *symbol);
const std::string *rig_name(const rigbase *rig);
bool rig_is(const rigbase *rig, const std::string& name);

#endif
