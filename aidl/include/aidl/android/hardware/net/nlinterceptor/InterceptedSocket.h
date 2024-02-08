/*
 * Changes from Qualcomm Innovation Center, Inc. are provided under the following license:
 * Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 */
#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>
//#include <android/binder_interface_utils.h>
//#include <android/binder_parcelable_utils.h>
//#include <android/binder_to_string.h>
#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl {
namespace android {
namespace hardware {
namespace net {
namespace nlinterceptor {
class InterceptedSocket {
public:
  typedef std::false_type fixed_size;
  static const char* descriptor;

  int32_t nlFamily = 0;
  int32_t portId = 0;

 // binder_status_t readFromParcel(const AParcel* parcel);
  //binder_status_t writeToParcel(AParcel* parcel) const;

  inline bool operator!=(const InterceptedSocket& rhs) const {
    return std::tie(nlFamily, portId) != std::tie(rhs.nlFamily, rhs.portId);
  }
  inline bool operator<(const InterceptedSocket& rhs) const {
    return std::tie(nlFamily, portId) < std::tie(rhs.nlFamily, rhs.portId);
  }
  inline bool operator<=(const InterceptedSocket& rhs) const {
    return std::tie(nlFamily, portId) <= std::tie(rhs.nlFamily, rhs.portId);
  }
  inline bool operator==(const InterceptedSocket& rhs) const {
    return std::tie(nlFamily, portId) == std::tie(rhs.nlFamily, rhs.portId);
  }
  inline bool operator>(const InterceptedSocket& rhs) const {
    return std::tie(nlFamily, portId) > std::tie(rhs.nlFamily, rhs.portId);
  }
  inline bool operator>=(const InterceptedSocket& rhs) const {
    return std::tie(nlFamily, portId) >= std::tie(rhs.nlFamily, rhs.portId);
  }

  //static const ::ndk::parcelable_stability_t _aidl_stability = ::ndk::STABILITY_VINTF;
  /*inline std::string toString() const {
    std::ostringstream os;
    os << "InterceptedSocket{";
    os << "nlFamily: " << ::android::internal::ToString(nlFamily);
    os << ", portId: " << ::android::internal::ToString(portId);
    os << "}";
    return os.str();
  }*/
};
}  // namespace nlinterceptor
}  // namespace net
}  // namespace hardware
}  // namespace android
}  // namespace aidl
