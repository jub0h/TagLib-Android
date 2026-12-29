# Preserve unsupported metadata entries when removing empty PropertyMap values.
# TagLib 2.3.2 rebuilds the map but does not copy its separate unsupported-data
# list, which silently discards opaque metadata.

set(_propertymap_source "${taglib_SOURCE_DIR}/taglib/toolkit/tpropertymap.cpp")
if(NOT EXISTS "${_propertymap_source}")
    message(FATAL_ERROR "TagLib 2.3.2 PropertyMap source was not found: ${_propertymap_source}")
endif()

file(READ "${_propertymap_source}" _propertymap_contents)

set(_propertymap_original [=[void PropertyMap::removeEmpty()
{
  PropertyMap m;
  for(const auto &[property, val] : std::as_const(*this)) {
    if(!val.isEmpty())
      m.insert(property, val);
  }
  *this = m;
}]=])

set(_propertymap_patched [=[void PropertyMap::removeEmpty()
{
  PropertyMap m;
  for(const auto &[property, val] : std::as_const(*this)) {
    if(!val.isEmpty())
      m.insert(property, val);
  }
  m.d->unsupported = d->unsupported;
  *this = m;
}]=])

string(FIND "${_propertymap_contents}" "${_propertymap_patched}" _patched_position)
if(NOT _patched_position EQUAL -1)
    message(STATUS "TagLib-Android PropertyMap unsupported-data preservation patch is already applied.")
else()
    string(FIND "${_propertymap_contents}" "${_propertymap_original}" _original_position)
    if(_original_position EQUAL -1)
        message(FATAL_ERROR "TagLib 2.3.2 PropertyMap::removeEmpty() differs from the expected implementation; refusing an unsafe preservation patch.")
    endif()

    string(REPLACE "${_propertymap_original}" "${_propertymap_patched}"
            _propertymap_updated "${_propertymap_contents}")
    file(WRITE "${_propertymap_source}" "${_propertymap_updated}")
    message(STATUS "Applied TagLib-Android PropertyMap unsupported-data preservation patch to TagLib 2.3.2.")
endif()
