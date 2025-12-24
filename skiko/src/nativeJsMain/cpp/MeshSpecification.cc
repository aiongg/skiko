#include <vector>
#include "SkMesh.h"
#include "SkColorSpace.h"
#include "common.h"

// Result wrapper for native targets
struct MeshSpecificationResult {
    sk_sp<SkMeshSpecification> specification;
    SkString error;
};

SKIKO_EXPORT KNativePointer org_jetbrains_skia_MeshSpecification__1nMake(
    KInt* attrData, KInt attrDataSize, KInt attrCount,
    KInt vertexStride,
    KInt* varyingData, KInt varyingDataSize, KInt varyingCount,
    KInteropPointer vertexShaderStr, KInteropPointer fragmentShaderStr,
    KNativePointer colorSpacePtr, KInt alphaType) {

    // Parse attributes
    std::vector<SkMeshSpecification::Attribute> attributes(attrCount);
    int attrIdx = 0;
    for (int i = 0; i < attrCount; i++) {
        SkMeshSpecification::Attribute::Type type =
            static_cast<SkMeshSpecification::Attribute::Type>(attrData[attrIdx++]);
        size_t offset = static_cast<size_t>(attrData[attrIdx++]);
        int nameLen = attrData[attrIdx++];
        std::string name;
        name.reserve(nameLen);
        for (int j = 0; j < nameLen; j++) {
            name += static_cast<char>(attrData[attrIdx++]);
        }
        attributes[i] = {type, offset, SkString(name.c_str())};
    }

    // Parse varyings
    std::vector<SkMeshSpecification::Varying> varyings(varyingCount);
    int varyingIdx = 0;
    for (int i = 0; i < varyingCount; i++) {
        SkMeshSpecification::Varying::Type type =
            static_cast<SkMeshSpecification::Varying::Type>(varyingData[varyingIdx++]);
        int nameLen = varyingData[varyingIdx++];
        std::string name;
        name.reserve(nameLen);
        for (int j = 0; j < nameLen; j++) {
            name += static_cast<char>(varyingData[varyingIdx++]);
        }
        varyings[i] = {type, SkString(name.c_str())};
    }

    // Get shaders
    SkString vertexShader = skString(vertexShaderStr);
    SkString fragmentShader = skString(fragmentShaderStr);

    // Get color space
    sk_sp<SkColorSpace> colorSpace;
    if (colorSpacePtr != nullptr) {
        SkColorSpace* cs = reinterpret_cast<SkColorSpace*>(colorSpacePtr);
        colorSpace = sk_ref_sp(cs);
    } else {
        colorSpace = SkColorSpace::MakeSRGBLinear();
    }

    // Create the specification
    SkMeshSpecification::Result skResult = SkMeshSpecification::Make(
        SkSpan<const SkMeshSpecification::Attribute>(attributes.data(), attributes.size()),
        static_cast<size_t>(vertexStride),
        SkSpan<const SkMeshSpecification::Varying>(varyings.data(), varyings.size()),
        vertexShader,
        fragmentShader,
        colorSpace,
        static_cast<SkAlphaType>(alphaType)
    );

    // Wrap result for native target
    MeshSpecificationResult* result = new MeshSpecificationResult{
        std::move(skResult.specification),
        std::move(skResult.error)
    };
    return reinterpret_cast<KNativePointer>(result);
}

SKIKO_EXPORT KInt org_jetbrains_skia_MeshSpecification__1nUniformSize(KNativePointer ptr) {
    SkMeshSpecification* spec = reinterpret_cast<SkMeshSpecification*>(ptr);
    return static_cast<KInt>(spec->uniformSize());
}

SKIKO_EXPORT KInt org_jetbrains_skia_MeshSpecification__1nUniformCount(KNativePointer ptr) {
    SkMeshSpecification* spec = reinterpret_cast<SkMeshSpecification*>(ptr);
    return static_cast<KInt>(spec->uniforms().size());
}

// Result functions for native targets

SKIKO_EXPORT KNativePointer org_jetbrains_skia_MeshSpecification__1Result_nGetPtr(KNativePointer ptr) {
    auto result = reinterpret_cast<MeshSpecificationResult*>(ptr);
    return reinterpret_cast<KNativePointer>(result->specification.release());
}

SKIKO_EXPORT KNativePointer org_jetbrains_skia_MeshSpecification__1Result_nGetError(KNativePointer ptr) {
    auto result = reinterpret_cast<MeshSpecificationResult*>(ptr);
    if (result->error.isEmpty()) {
        return static_cast<KNativePointer>(nullptr);
    } else {
        return reinterpret_cast<KNativePointer>(&(result->error));
    }
}

SKIKO_EXPORT void org_jetbrains_skia_MeshSpecification__1Result_nDestroy(KNativePointer ptr) {
    delete reinterpret_cast<MeshSpecificationResult*>(ptr);
}
