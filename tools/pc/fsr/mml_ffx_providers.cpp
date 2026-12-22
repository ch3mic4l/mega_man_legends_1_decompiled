// The provider list of our build of AMD's FidelityFX upscaler kit: FSR 3.1 and FSR 2.3, both compiled from the kit's
// source (tools/pc/fsr_sdk.py). The kit declares these two functions in api/internal/ffx_provider.h and leaves their
// definition to its own (unpublished) library build; this is ours. The newest version first: it is the one a context
// gets when no version is asked for. Written by this project.
#include "ffx_provider.h"
#include "ffx_provider_fsr2.h"
#include "ffx_provider_fsr3upscale.h"

#include <array>

static std::array<ffxProvider *, 2> mml_ffx_providers()
{
    return {&ffxProvider_FSR3Upscale::GetInstance(), &ffxProvider_FSR2::GetInstance()};
}

ffxProvider *GetProvider(ffxStructType_t descType, uint64_t overrideId, void *device, std::optional<ffxProviderExternal> &extProviderSlot)
{
    auto list = mml_ffx_providers();
    return GetProvider(descType, overrideId, device, extProviderSlot, std::span<ffxProvider *const>(list.data(), list.size()));
}

uint64_t GetProviderVersions(ffxStructType_t descType, void *device, uint64_t capacity, uint64_t *versionIds, const char **versionNames,
                             std::optional<ffxProviderExternal> &extProviderSlot)
{
    auto list = mml_ffx_providers();
    return GetProviderVersions(descType, device, capacity, versionIds, versionNames, extProviderSlot,
                               std::span<ffxProvider *const>(list.data(), list.size()));
}
