function(taglib_android_scan_replace VAR FILE OLD NEW LABEL)
    string(FIND "${${VAR}}" "${OLD}" _pos)
    if(_pos EQUAL -1)
        message(FATAL_ERROR "TagLib 2.3.2 ${LABEL} block changed in ${FILE}; refusing an unsafe scan patch.")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _out "${${VAR}}")
    set(${VAR} "${_out}" PARENT_SCOPE)
endfunction()

# Ogg page indexing is the only admitted traversal that retains one heap object
# per traversed element without an upstream element ceiling. Count each indexed
# page against the session container budget so a multiplexed or hostile stream
# cannot grow an unbounded page list. Outside parser construction no budget is
# installed and the cumulative stream scan budgets remain the backstop.
set(_f "${taglib_SOURCE_DIR}/taglib/ogg/oggfile.cpp")
if(NOT EXISTS "${_f}")
    message(FATAL_ERROR "TagLib 2.3.2 scan source was not found: ${_f}")
endif()
file(READ "${_f}" _c)
if(_c MATCHES "taglib_android_container_budget.h")
    if(NOT _c MATCHES "taglib_android::containerBudget")
        message(FATAL_ERROR "A partial TagLib-Android scan patch was detected in taglib/ogg/oggfile.cpp; refusing to continue.")
    endif()
else()
    taglib_android_scan_replace(_c "${_f}" [=[#include "oggfile.h"]=] [=[#include "oggfile.h"
#include "taglib_android_container_budget.h"]=] "taglib/ogg/oggfile.cpp include")
    taglib_android_scan_replace(_c "${_f}" [=[    nextPage->setFirstPacketIndex(packetIndex);
    if(limitPacketSize && !addPacketPartSize(nextPage)) {
      debug("Ogg::File::readPages() -- Maximum packet size exceeded");
      delete nextPage;
      return false;
    }
    d->pages.append(nextPage);]=] [=[    nextPage->setFirstPacketIndex(packetIndex);
    if(limitPacketSize && !addPacketPartSize(nextPage)) {
      debug("Ogg::File::readPages() -- Maximum packet size exceeded");
      delete nextPage;
      return false;
    }
    if(!taglib_android::containerBudgetCountTotal() ||
       !taglib_android::containerBudgetCheckLevel(d->pages.size() + 1U)) {
      debug("Ogg::File::readPages() -- Indexed page budget exceeded");
      delete nextPage;
      return false;
    }
    d->pages.append(nextPage);]=] "Ogg indexed page traversal")
    file(WRITE "${_f}" "${_c}")
endif()
message(STATUS "Applied TagLib-Android scan and traversal budgets to TagLib 2.3.2.")
