# Checks the stack effects in core/include/vm_optable.h (pop, push) against the
# code of each instruction in core/bgdrtm/src/vm_ops.h: the native backend
# works out the stack depth with them, so a wrong one makes wrong C.
#   cmake -DSOURCE=<repository> -P optable_effects.cmake
#
# For each macro it follows the stack pointer through the code in order:
# *VM_SP++, *--VM_SP, VM_SP++, VM_SP--, VM_SP -= n, VM_SP += n move it; an
# access below the starting top (VM_SP[-2] at the start, *VM_SP after a --)
# is a value the instruction needs. pop is the most it needs, push what it
# leaves. A macro that reads VM_SP[...A...] must say -1 -1, and one that takes
# p->params off, -2 and the values it pushes.

if (NOT SOURCE)
  get_filename_component (SOURCE "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
endif ()

file (READ "${SOURCE}/core/bgdrtm/src/vm_ops.h" _ops)
file (READ "${SOURCE}/core/include/vm_optable.h" _table)

# One line per macro; no semicolons, so the lines can be a list.
string (REPLACE "\\\n" " " _ops "${_ops}")
string (REPLACE ";" "<SEMI>" _ops "${_ops}")
string (REPLACE "\n" ";" _lines "${_ops}")

set (_token "\\*[ ]*VM_SP[ ]*\\+\\+|\\*[ ]*--[ ]*VM_SP|VM_SP[ ]*\\+\\+|\\+\\+[ ]*VM_SP|VM_SP[ ]*--|--[ ]*VM_SP|VM_SP[ ]*-=[ ]*[0-9]+|VM_SP[ ]*\\+=[ ]*[0-9]+|VM_SP\\[[ ]*-?[0-9]+[ ]*\\]|\\*[ ]*VM_SP")

set (_macros)
foreach (_line IN LISTS _lines)
  if (NOT _line MATCHES "^#define (VMOP_[A-Z0-9_]+)\\( A \\) do {(.*)} while \\( 0 \\)")
    continue ()
  endif ()
  set (_name "${CMAKE_MATCH_1}")
  set (_body "${CMAKE_MATCH_2}")
  # Messages and debugger hooks only read.
  string (REGEX REPLACE "fprintf\\([^<]*\\) <SEMI>" "" _body "${_body}")
  string (REGEX REPLACE "BGD_TRACE\\([^<]*<SEMI>" "" _body "${_body}")

  if (_body MATCHES "p->params")
    string (REGEX MATCHALL "VM_SP[ ]*\\+\\+" _ups "${_body}")
    list (LENGTH _ups _push)
    set (_effect_${_name} "-2 ${_push}")
  elseif (_body MATCHES "VM_SP\\[[^]]*A[^]]*\\]")
    if (_body MATCHES "VM_SP[ ]*(\\+\\+|--|-=|\\+=)|(\\+\\+|--)[ ]*VM_SP")
      message (SEND_ERROR "${_name} reads VM_SP[...A...] and moves the stack: the table can't say it")
    endif ()
    set (_effect_${_name} "-1 -1")
  else ()
    string (REGEX MATCHALL "${_token}" _tokens "${_body}")
    set (_offset 0)
    set (_need 0)
    foreach (_t IN LISTS _tokens)
      set (_access "")
      if (_t MATCHES "^\\*[ ]*VM_SP[ ]*\\+\\+$")
        set (_access ${_offset})
        math (EXPR _offset "${_offset} + 1")
      elseif (_t MATCHES "^\\*[ ]*--")
        math (EXPR _offset "${_offset} - 1")
        set (_access ${_offset})
      elseif (_t MATCHES "^(VM_SP[ ]*\\+\\+|\\+\\+[ ]*VM_SP)$")
        math (EXPR _offset "${_offset} + 1")
      elseif (_t MATCHES "^(VM_SP[ ]*--|--[ ]*VM_SP)$")
        math (EXPR _offset "${_offset} - 1")
      elseif (_t MATCHES "^VM_SP[ ]*-=[ ]*([0-9]+)$")
        math (EXPR _offset "${_offset} - ${CMAKE_MATCH_1}")
      elseif (_t MATCHES "^VM_SP[ ]*\\+=[ ]*([0-9]+)$")
        math (EXPR _offset "${_offset} + ${CMAKE_MATCH_1}")
      elseif (_t MATCHES "^VM_SP\\[[ ]*(-?[0-9]+)[ ]*\\]$")
        math (EXPR _access "${_offset} + ${CMAKE_MATCH_1}")
      else ()   # *VM_SP
        set (_access ${_offset})
      endif ()
      if (NOT _access STREQUAL "" AND _access LESS 0)
        math (EXPR _below "0 - ${_access}")
        if (_below GREATER _need)
          set (_need ${_below})
        endif ()
      endif ()
      if (_offset LESS 0)
        math (EXPR _below "0 - ${_offset}")
        if (_below GREATER _need)
          set (_need ${_below})
        endif ()
      endif ()
    endforeach ()
    math (EXPR _push "${_need} + ${_offset}")
    set (_effect_${_name} "${_need} ${_push}")
  endif ()
  list (APPEND _macros ${_name})
endforeach ()

list (LENGTH _macros _count)
if (_count LESS 200)
  message (FATAL_ERROR "Read only ${_count} instruction macros from vm_ops.h")
endif ()

string (REGEX MATCHALL "(X|ALT)\\( MN_[^,]+, VMOP_[A-Z0-9_]+, [0-9], -?[0-9]+, -?[0-9]+ \\)" _rows "${_table}")
list (LENGTH _rows _nrows)
if (_nrows LESS 300)
  message (FATAL_ERROR "Read only ${_nrows} rows from vm_optable.h: is every row X( opcode, macro, length, pop, push )?")
endif ()

set (_errors 0)
foreach (_row IN LISTS _rows)
  string (REGEX MATCH "(VMOP_[A-Z0-9_]+), [0-9], (-?[0-9]+), (-?[0-9]+)" _ "${_row}")
  set (_name "${CMAKE_MATCH_1}")
  set (_said "${CMAKE_MATCH_2} ${CMAKE_MATCH_3}")
  if (NOT DEFINED _effect_${_name})
    message (SEND_ERROR "${_name} is in vm_optable.h but not defined as VMOP_x( A ) do { ... } while ( 0 ) in vm_ops.h")
    math (EXPR _errors "${_errors} + 1")
  elseif (NOT _effect_${_name} STREQUAL _said)
    message (SEND_ERROR "${_row}: vm_ops.h gives pop, push ${_effect_${_name}}")
    math (EXPR _errors "${_errors} + 1")
  endif ()
endforeach ()

if (_errors)
  message (FATAL_ERROR "${_errors} rows of vm_optable.h do not match vm_ops.h")
endif ()
message (STATUS "${_nrows} rows of vm_optable.h match the ${_count} macros of vm_ops.h")
