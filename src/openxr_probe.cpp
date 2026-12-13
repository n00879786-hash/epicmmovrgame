#include "openxr_probe.h"

#ifdef EPICMMO_OPENXR
#include <openxr/openxr.h>
#include <cstring>
#endif

namespace epic {

std::string openxrRuntimeStatus() {
#ifdef EPICMMO_OPENXR
  XrInstance instance{};
  XrApplicationInfo app{};
  app.applicationVersion = 1;
  app.apiVersion = XR_CURRENT_API_VERSION;
  std::memcpy(app.applicationName, "EpicMMOVR", 10);

  XrInstanceCreateInfo info{XR_TYPE_INSTANCE_CREATE_INFO};
  info.applicationInfo = app;
  const XrResult result = xrCreateInstance(&info, &instance);
  if (result != XR_SUCCESS) return "OpenXR runtime unavailable";

  XrSystemId system = XR_NULL_SYSTEM_ID;
  XrSystemGetInfo getInfo{XR_TYPE_SYSTEM_GET_INFO};
  getInfo.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
  const XrResult systemResult = xrGetSystem(instance, &getInfo, &system);
  xrDestroyInstance(instance);
  if (systemResult != XR_SUCCESS) return "OpenXR runtime found; no HMD detected";
  return "OpenXR runtime found; HMD detected";
#else
  return "OpenXR SDK not linked";
#endif
}

} // namespace epic
