cmake_minimum_required (VERSION 3.19)

file (STRINGS "${PS4_ASSETS}/pkg.env" _metadata REGEX "^(TITLE|TITLE_ID|CONTENT_ID|VERSION)=")
foreach (_entry IN LISTS _metadata)
  if (_entry MATCHES "^([^=]+)=(.*)$")
    set (_key "${CMAKE_MATCH_1}")
    string (STRIP "${CMAKE_MATCH_2}" _value)
    if (_value MATCHES "^\"(.*)\"$")
      set (_value "${CMAKE_MATCH_1}")
    elseif (_value MATCHES "^'(.*)'$")
      set (_value "${CMAKE_MATCH_1}")
    endif ()
    set ("_${_key}" "${_value}")
  endif ()
endforeach ()
foreach (_key IN ITEMS TITLE TITLE_ID CONTENT_ID VERSION)
  if (NOT DEFINED _${_key} OR "${_${_key}}" STREQUAL "")
    message (FATAL_ERROR "Missing ${_key} in ${PS4_ASSETS}/pkg.env")
  endif ()
endforeach ()
string (FIND "${_CONTENT_ID}" "-${_TITLE_ID}_" _title_id_position)
if (_title_id_position EQUAL -1)
  message (FATAL_ERROR "The PS4 Content ID must contain the Title ID in pkg.env")
endif ()

file (REMOVE_RECURSE "${PS4_PKG_ROOT}")
file (MAKE_DIRECTORY "${PS4_PKG_ROOT}/sce_module" "${PS4_PKG_ROOT}/sce_sys/about")
set (_eboot "${PS4_PKG_ROOT}/eboot.bin")
execute_process (
  COMMAND "${PS4_CREATE_FSELF}" "-in=${PS4_ELF}" "-out=${PS4_PKG_ROOT}/bgdi.oelf"
    --eboot "${_eboot}" --paid 0x3800000000000011
  COMMAND_ERROR_IS_FATAL ANY
)
file (SIZE "${_eboot}" _eboot_size)
if (_eboot_size EQUAL 0)
  message (FATAL_ERROR "create-fself produced an empty eboot.bin")
endif ()
file (COPY ${PS4_DEMOS} "${PS4_ASSETS}/key2joy.cfg" DESTINATION "${PS4_PKG_ROOT}")
configure_file ("${PS4_HELLO}" "${PS4_PKG_ROOT}/main.dcb" COPYONLY)

foreach (_sample IN ITEMS hello_world input)
  set (_sample_root "${PS4_SDK}/samples/${_sample}")
  if (IS_DIRECTORY "${_sample_root}/sce_module")
    file (COPY "${_sample_root}/sce_module/" DESTINATION "${PS4_PKG_ROOT}/sce_module")
  endif ()
  if (EXISTS "${_sample_root}/sce_sys/about/right.sprx")
    file (COPY "${_sample_root}/sce_sys/about/right.sprx" DESTINATION "${PS4_PKG_ROOT}/sce_sys/about")
  endif ()
endforeach ()
foreach (_required IN ITEMS libc.prx libSceFios2.prx)
  set (_module "${PS4_PKG_ROOT}/sce_module/${_required}")
  if (NOT EXISTS "${_module}")
    message (FATAL_ERROR "PS4 packaging error: missing sce_module/${_required}")
  endif ()
  file (SIZE "${_module}" _module_size)
  if (_module_size EQUAL 0)
    message (FATAL_ERROR "PS4 packaging error: empty sce_module/${_required}")
  endif ()
endforeach ()

set (_sfo "${PS4_PKG_ROOT}/sce_sys/param.sfo")
execute_process (COMMAND "${PS4_PKGTOOL}" sfo_new "${_sfo}" COMMAND_ERROR_IS_FATAL ANY)
function (_ps4_sfo_entry name type size value)
  execute_process (
    COMMAND "${PS4_PKGTOOL}" sfo_setentry "${_sfo}" "${name}" --type "${type}" --maxsize "${size}" --value "${value}"
    COMMAND_ERROR_IS_FATAL ANY
  )
endfunction ()
_ps4_sfo_entry (APP_TYPE Integer 4 1)
_ps4_sfo_entry (APP_VER Utf8 8 "${_VERSION}")
_ps4_sfo_entry (ATTRIBUTE Integer 4 0)
_ps4_sfo_entry (CATEGORY Utf8 4 gd)
_ps4_sfo_entry (CONTENT_ID Utf8 48 "${_CONTENT_ID}")
_ps4_sfo_entry (DOWNLOAD_DATA_SIZE Integer 4 0)
_ps4_sfo_entry (SYSTEM_VER Integer 4 0)
_ps4_sfo_entry (TITLE Utf8 128 "${_TITLE}")
_ps4_sfo_entry (TITLE_ID Utf8 12 "${_TITLE_ID}")
_ps4_sfo_entry (VERSION Utf8 8 "${_VERSION}")

execute_process (
  COMMAND "${PS4_PYTHON}" "${PS4_ICON_SCRIPT}" "${PS4_PKG_ROOT}/sce_sys/icon0.png"
  COMMAND_ERROR_IS_FATAL ANY
)
set (_files eboot.bin sce_sys/param.sfo sce_sys/icon0.png main.dcb key2joy.cfg)
if (EXISTS "${PS4_PKG_ROOT}/sce_sys/about/right.sprx")
  list (APPEND _files sce_sys/about/right.sprx)
endif ()
file (GLOB_RECURSE _modules LIST_DIRECTORIES false RELATIVE "${PS4_PKG_ROOT}" "${PS4_PKG_ROOT}/sce_module/*")
list (APPEND _files ${_modules})
foreach (_dcb IN LISTS PS4_DEMOS)
  get_filename_component (_name "${_dcb}" NAME)
  if (NOT _name STREQUAL "main.dcb")
    list (APPEND _files "${_name}")
  endif ()
endforeach ()
list (JOIN _files " " _gp4_files)
execute_process (
  COMMAND "${PS4_CREATE_GP4}" -out pkg.gp4 "--content-id=${_CONTENT_ID}" --files "${_gp4_files}"
  WORKING_DIRECTORY "${PS4_PKG_ROOT}"
  COMMAND_ERROR_IS_FATAL ANY
)
execute_process (
  COMMAND "${PS4_PKGTOOL}" pkg_build pkg.gp4 .
  WORKING_DIRECTORY "${PS4_PKG_ROOT}"
  COMMAND_ERROR_IS_FATAL ANY
)
set (_pkg "${PS4_PKG_ROOT}/${_CONTENT_ID}.pkg")
if (NOT EXISTS "${_pkg}")
  file (GLOB _packages "${PS4_PKG_ROOT}/*.pkg")
  list (LENGTH _packages _count)
  if (NOT _count EQUAL 1)
    message (FATAL_ERROR "Expected one PS4 package in ${PS4_PKG_ROOT}")
  endif ()
  list (GET _packages 0 _pkg)
endif ()
file (RENAME "${_pkg}" "${PS4_OUTPUT}")
