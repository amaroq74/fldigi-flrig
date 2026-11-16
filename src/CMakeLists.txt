set(FLRIG_SOURCES
    xmlrpcpp/XmlRpcClient.cpp
    xmlrpcpp/XmlRpcDispatch.cpp
    xmlrpcpp/XmlRpcMutex.cpp
    xmlrpcpp/XmlRpcServerConnection.cpp
    xmlrpcpp/XmlRpcServer.cpp
    xmlrpcpp/XmlRpcServerMethod.cpp
    xmlrpcpp/XmlRpcSocket.cpp
    xmlrpcpp/XmlRpcSource.cpp
    xmlrpcpp/XmlRpcUtil.cpp
    xmlrpcpp/XmlRpcValue.cpp
    rigs/rigbase.cxx
    rigs/rigs.cxx
    rigs/xcvr_state.cxx
    rigs/elad/FDMDUO.cxx
    rigs/elecraft/K2.cxx
    rigs/elecraft/K3.cxx
    rigs/elecraft/KX3.cxx
    rigs/elecraft/K4.cxx
    rigs/icom/ICbase.cxx
    rigs/icom/IC703.cxx
    rigs/icom/IC705.cxx
    rigs/icom/IC706MKIIG.cxx
    rigs/icom/IC718.cxx
    rigs/icom/IC728.cxx
    rigs/icom/IC735.cxx
    rigs/icom/IC746.cxx
    rigs/icom/IC751.cxx
    rigs/icom/IC756.cxx
    rigs/icom/IC756PRO2.cxx
    rigs/icom/IC756PRO3.cxx
    rigs/icom/IC910.cxx
    rigs/icom/IC7000.cxx
    rigs/icom/IC7100.cxx
    rigs/icom/IC7200.cxx
    rigs/icom/IC7300.cxx
    rigs/icom/IC7410.cxx
    rigs/icom/IC7600.cxx
    rigs/icom/IC7610.cxx
    rigs/icom/IC7800.cxx
    rigs/icom/IC7851.cxx
    rigs/icom/IC9100.cxx
    rigs/icom/IC9700.cxx
    rigs/icom/IC7700.cxx
    rigs/icom/ICF8101.cxx
    rigs/icom/ICR71.cxx
    rigs/kenwood/TrxAVR.cxx
    rigs/kenwood/KENWOOD.cxx
    rigs/kenwood/TS140.cxx
    rigs/kenwood/TS440.cxx
    rigs/kenwood/TS450S.cxx
    rigs/kenwood/TS480HX.cxx
    rigs/kenwood/TS480SAT.cxx
    rigs/kenwood/TS570.cxx
    rigs/kenwood/TS590S.cxx
    rigs/kenwood/TS590SG.cxx
    rigs/kenwood/TS790.cxx
    rigs/kenwood/TS850.cxx
    rigs/kenwood/TS870S.cxx
    rigs/kenwood/TS890S.cxx
    rigs/kenwood/TS940S.cxx
    rigs/kenwood/TS950.cxx
    rigs/kenwood/TS990.cxx
    rigs/kenwood/TS2000.cxx
    rigs/lab599/TX500.cxx
    rigs/other/AOR5K.cxx
    rigs/other/FLEX1500.cxx
    rigs/other/PCR1000.cxx
    rigs/other/PowerSDR.cxx
    rigs/other/RAY152.cxx
    rigs/other/SmartSDR.cxx
    rigs/other/sunsdr2.cxx
    rigs/other/tcisdr.cxx
    rigs/other/trusdx.cxx
    rigs/other/TMD710.cxx
    rigs/qrp_labs/QCXplus.cxx
    rigs/qrp_labs/QDX.cxx
    rigs/qrp_labs/QMX.cxx
    rigs/tentec/TT516.cxx
    rigs/tentec/DELTA-II.cxx
    rigs/tentec/TT538.cxx
    rigs/tentec/TT550.cxx
    rigs/tentec/TT563.cxx
    rigs/tentec/TT566.cxx
    rigs/tentec/TT588.cxx
    rigs/tentec/TT599.cxx
    rigs/xiegu/Xiegu-5105.cxx
    rigs/xiegu/Xiegu-G90.cxx
    rigs/xiegu/G90.v4.cxx
    rigs/xiegu/X6100.cxx
    rigs/xiegu/X6200.cxx
    rigs/yaesu/FT100D.cxx
    rigs/yaesu/FT450.cxx
    rigs/yaesu/FT450D.cxx
    rigs/yaesu/FT710.cxx
    rigs/yaesu/FT736R.cxx
    rigs/yaesu/FT747.cxx
    rigs/yaesu/FT747GX.cxx
    rigs/yaesu/FT757GX2.cxx
    rigs/yaesu/FT767.cxx
    rigs/yaesu/FT817.cxx
    rigs/yaesu/FT817BB.cxx
    rigs/yaesu/FT818.cxx
    rigs/yaesu/FT847.cxx
    rigs/yaesu/FT857D.cxx
    rigs/yaesu/FT890.cxx
    rigs/yaesu/FT891.cxx
    rigs/yaesu/FT900.cxx
    rigs/yaesu/FT920.cxx
    rigs/yaesu/FT950.cxx
    rigs/yaesu/FT990.cxx
    rigs/yaesu/FT990a.cxx
    rigs/yaesu/FT991.cxx
    rigs/yaesu/FT991A.cxx
    rigs/yaesu/FT1000.cxx
    rigs/yaesu/FT1000MP.cxx
    rigs/yaesu/FT1000MP_A.cxx
    rigs/yaesu/FT2000.cxx
    rigs/yaesu/FTdx101D.cxx
    rigs/yaesu/FTdx10.cxx
    rigs/yaesu/FTdx1200.cxx
    rigs/yaesu/FTdx3000.cxx
    rigs/yaesu/FT5000.cxx
    rigs/yaesu/FTdx9000.cxx
    rigs/yaesu/FTX_1.cxx
    fileselector/fileselect.cxx
    support/debug.cxx
    support/dialogs.cxx
    support/gpio_ptt.cxx
    support/ptt.cxx
    support/rig_io.cxx
    support/serial.cxx
    support/socket.cxx
    support/socket_io.cxx
    support/status.cxx
    support/support.cxx
    support/read_rig.cxx
    support/restore_rig.cxx
    support/init_rig.cxx
    support/TT550_support.cxx
    support/init_user_interface.cxx
    support/threads.cxx
    support/timeops.cxx
    support/trace.cxx
    support/util.cxx
    wc/tci_io.cxx
    wc/WSclient.cxx
    UI/K3_ui.cxx
    UI/KX3_ui.cxx
    UI/K4_ui.cxx
    UI/rigpanel.cxx
    UI/meters_dialog.cxx
    UI/ui_trace.cxx
    widgets/ascii.cxx
    widgets/combo.cxx
    widgets/Fl_SigBar.cxx
    widgets/flbrowser2.cxx
    widgets/flinput2.cxx
    widgets/flslider2.cxx
    widgets/font_browser.cxx
    widgets/FreqControl.cxx
    widgets/Fl_Text_Buffer_mod.cxx
    widgets/Fl_Text_Display_mod.cxx
    widgets/Fl_Text_Editor_mod.cxx
    widgets/FTextView.cxx
    widgets/pl_tones.cxx
    widgets/ValueSlider.cxx
    widgets/hspinner.cxx
    support/tod_clock.cxx
    server/xml_server.cxx
    server/xmlrpc_rig.cxx
    cwio/cwio.cxx
    cwio/morse.cxx
    cwio/cwioUI.cxx
    cwio/precise_time.cxx
    cmedia/cmedia.cxx
    cmedia/hid.cxx
    cmedia/tmate2.cxx
    fskio/fsk.cxx
    fskio/fskioUI.cxx
    log/cwlog.cxx
    log/fsklog.cxx
    graphics/pixmaps.cxx
    graphics/pixmaps_tango.cxx
    graphics/icons.cxx
    graphics/images.cxx
    gpio/gpio_common.cxx
    main.cxx
)

add_executable(flrig ${FLRIG_SOURCES})

# Dave's established build layout keeps the finished program at the top of
# the source tree, beside configure.ac.  Do the same for CMake.
set_target_properties(flrig PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}"
)

# Multi-config generators append a configuration directory unless each
# configuration is explicitly given the same destination.
foreach(_cfg DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    set_target_properties(flrig PROPERTIES
        "RUNTIME_OUTPUT_DIRECTORY_${_cfg}" "${PROJECT_SOURCE_DIR}"
    )
endforeach()

if(WIN32)
    enable_language(RC)
    target_sources(flrig PRIVATE flrig-rc.rc support/mingw.c)
    set_source_files_properties(flrig-rc.rc PROPERTIES
        COMPILE_OPTIONS "-I${CMAKE_CURRENT_SOURCE_DIR}/include;-I${PROJECT_SOURCE_DIR}/data/win32")
    set_target_properties(flrig PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# Put the CMake-generated config.h ahead of all source-tree include paths.
# This is intentionally BEFORE so a stale Autotools src/config.h cannot leak
# platform definitions (for example __WIN32__) into a native Linux build.
target_include_directories(flrig BEFORE PRIVATE
    ${FLRIG_GENERATED_DIR}
)

target_include_directories(flrig PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/xmlrpcpp
)

target_compile_options(flrig PRIVATE
    ${FLTK_CXXFLAGS_LIST}
    -pipe
    -Wall
    -fexceptions
)

if(MSVC)
    # Not currently a supported build path; retained to keep target properties sane.
else()
    target_compile_options(flrig PRIVATE $<$<CONFIG:Release>:-O2>)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(flrig PRIVATE _DEBUG)
else()
    target_compile_definitions(flrig PRIVATE NDEBUG)
endif()

if(WIN32)
    target_compile_definitions(flrig PRIVATE _WINDOWS __WIN32__ __MINGW32__)
    if(MINGW)
        target_compile_options(flrig PRIVATE -mthreads)
        target_link_options(flrig PRIVATE -mthreads)
    endif()
endif()

if(FLRIG_HAVE_LIBGPIOD)
    target_compile_definitions(flrig PRIVATE USE_LIBGPIOD=1)
    target_include_directories(flrig PRIVATE ${LIBGPIOD_INCLUDE_DIRS})
    target_compile_options(flrig PRIVATE ${LIBGPIOD_CFLAGS_OTHER})
    target_link_directories(flrig PRIVATE ${LIBGPIOD_LIBRARY_DIRS})
    target_link_libraries(flrig PRIVATE ${LIBGPIOD_LIBRARIES})
else()
    target_compile_definitions(flrig PRIVATE USE_LIBGPIOD=0)
endif()

# fltk-config is deliberately used here.  It matches the established flrig
# build and, importantly, works for both the native /usr/local FLTK 1.4.5
# installation and the MXE target-specific fltk-config.
target_link_libraries(flrig PRIVATE ${FLTK_LDFLAGS_LIST} Threads::Threads)

if(WIN32)
    target_link_libraries(flrig PRIVATE wsock32 ws2_32 winmm setupapi hid)
elseif(APPLE)
    find_library(IOKIT_FRAMEWORK IOKit REQUIRED)
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation REQUIRED)
    target_link_libraries(flrig PRIVATE ${IOKIT_FRAMEWORK} ${COREFOUNDATION_FRAMEWORK})
else()
    if(UDEV_LIBRARY)
        target_include_directories(flrig PRIVATE ${UDEV_INCLUDE_DIR})
        target_link_libraries(flrig PRIVATE ${UDEV_LIBRARY})
    endif()
    if(CMAKE_DL_LIBS)
        target_link_libraries(flrig PRIVATE ${CMAKE_DL_LIBS})
    endif()
endif()

install(TARGETS flrig RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
