/* Our stand-in for `ffxProviderExternal`, the driver-side provider slot AMD's kit names in api/internal but does
 * not define in its public source (tools/pc/fsr_sdk.py includes this file into its unpacked copy of
 * ffx_provider.h, just before `struct InternalContextHeader`). Always empty: this build has the two providers
 * compiled from source and never loads one from a driver. Written by this project. */
#ifndef MML_FFX_PROVIDER_EXTERNAL_H
#define MML_FFX_PROVIDER_EXTERNAL_H

class ffxProviderExternal final : public ffxProvider
{
public:
    ffxProviderExternal(void *device, uint64_t descType) : ffxProvider(0, 0, "")
    {
        (void)device;
        (void)descType;
    }
    bool Valid() const { return false; }
    bool CanProvide(uint64_t) const override { return false; }
    bool IsSupported(void *) const override { return false; }
    ffxReturnCode_t CreateContext(ffxContext *, ffxCreateContextDescHeader *, Allocator &) override { return FFX_API_RETURN_NO_PROVIDER; }
    ffxReturnCode_t DestroyContext(ffxContext *, Allocator &) override { return FFX_API_RETURN_NO_PROVIDER; }
    ffxReturnCode_t Configure(ffxContext *, const ffxConfigureDescHeader *) const override { return FFX_API_RETURN_NO_PROVIDER; }
    ffxReturnCode_t Query(ffxContext *, ffxQueryDescHeader *) const override { return FFX_API_RETURN_NO_PROVIDER; }
    ffxReturnCode_t Dispatch(ffxContext *, const ffxDispatchDescHeader *) const override { return FFX_API_RETURN_NO_PROVIDER; }
};

#endif
