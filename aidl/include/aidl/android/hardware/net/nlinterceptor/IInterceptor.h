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
#include <aidl/android/hardware/net/nlinterceptor/InterceptedSocket.h>
#include <aidl/android/hardware/net/nlinterceptor/ScopedAStatus.h>
#include <aidl/android/hardware/net/nlinterceptor/ICInterface.h>

#ifdef BINDER_STABILITY_SUPPORT
#include <android/binder_stability.h>
#endif  // BINDER_STABILITY_SUPPORT

namespace aidl::android::hardware::net::nlinterceptor {
class InterceptedSocket;
}  // namespace aidl::android::hardware::net::nlinterceptor
namespace aidl {
namespace android {
namespace hardware {
namespace net {
namespace nlinterceptor {
class IInterceptorDelegator;

class IInterceptor : public ::ndk::ICInterface {
public:
  typedef IInterceptorDelegator DefaultDelegator;
  static const char* descriptor;
  IInterceptor();
  virtual ~IInterceptor();

  static const int32_t version = 1;
  static inline const std::string hash = "32dabbc53f6f51763228400e3dea8e11c36d677f";
  //static constexpr uint32_t TRANSACTION_createSocket = FIRST_CALL_TRANSACTION + 0;
  //static constexpr uint32_t TRANSACTION_closeSocket = FIRST_CALL_TRANSACTION + 1;
  //static constexpr uint32_t TRANSACTION_subscribeGroup = FIRST_CALL_TRANSACTION + 2;
  //static constexpr uint32_t TRANSACTION_unsubscribeGroup = FIRST_CALL_TRANSACTION + 3;

  //static std::shared_ptr<IInterceptor> fromBinder(const ::ndk::SpAIBinder& binder);
  //static binder_status_t writeToParcel(AParcel* parcel, const std::shared_ptr<IInterceptor>& instance);
  //static binder_status_t readFromParcel(const AParcel* parcel, std::shared_ptr<IInterceptor>* instance);
  static bool setDefaultImpl(const std::shared_ptr<IInterceptor>& impl);
  static const std::shared_ptr<IInterceptor>& getDefaultImpl();
  virtual ::ndk::ScopedAStatus createSocket(int32_t in_nlFamily, int32_t in_clientNlPid, const std::string& in_clientName, ::aidl::android::hardware::net::nlinterceptor::InterceptedSocket* _aidl_return) = 0;
  virtual ::ndk::ScopedAStatus closeSocket(const ::aidl::android::hardware::net::nlinterceptor::InterceptedSocket& in_handle) = 0;
  virtual ::ndk::ScopedAStatus subscribeGroup(const ::aidl::android::hardware::net::nlinterceptor::InterceptedSocket& in_handle, int32_t in_nlGroup) = 0;
  virtual ::ndk::ScopedAStatus unsubscribeGroup(const ::aidl::android::hardware::net::nlinterceptor::InterceptedSocket& in_handle, int32_t in_nlGroup) = 0;
  virtual ::ndk::ScopedAStatus getInterfaceVersion(int32_t* _aidl_return) = 0;
  virtual ::ndk::ScopedAStatus getInterfaceHash(std::string* _aidl_return) = 0;
private:
  static std::shared_ptr<IInterceptor> default_impl;
};
class IInterceptorDefault : public IInterceptor {
public:
  ::ndk::ScopedAStatus createSocket(int32_t in_nlFamily, int32_t in_clientNlPid, const std::string& in_clientName, ::aidl::android::hardware::net::nlinterceptor::InterceptedSocket* _aidl_return) override;
  ::ndk::ScopedAStatus closeSocket(const ::aidl::android::hardware::net::nlinterceptor::InterceptedSocket& in_handle) override;
  ::ndk::ScopedAStatus subscribeGroup(const ::aidl::android::hardware::net::nlinterceptor::InterceptedSocket& in_handle, int32_t in_nlGroup) override;
  ::ndk::ScopedAStatus unsubscribeGroup(const ::aidl::android::hardware::net::nlinterceptor::InterceptedSocket& in_handle, int32_t in_nlGroup) override;
  ::ndk::ScopedAStatus getInterfaceVersion(int32_t* _aidl_return) override;
  ::ndk::ScopedAStatus getInterfaceHash(std::string* _aidl_return) override;
//  ::ndk::SpAIBinder asBinder() override;
//  bool isRemote() override;
};
}  // namespace nlinterceptor
}  // namespace net
}  // namespace hardware
}  // namespace android
}  // namespace aidl
