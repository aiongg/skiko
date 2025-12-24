#include <jni.h>
#include <vector>
#include "SkMesh.h"
#include "SkColorSpace.h"
#include "interop.hh"

static void deleteMeshSpecification(SkMeshSpecification* spec) {
    spec->unref();
}

extern "C" JNIEXPORT jlong JNICALL Java_org_jetbrains_skia_MeshSpecificationKt__1nMake(
    JNIEnv* env, jclass jclass,
    jintArray attrDataArr, jint attrDataSize, jint attrCount,
    jint vertexStride,
    jintArray varyingDataArr, jint varyingDataSize, jint varyingCount,
    jstring vertexShaderStr, jstring fragmentShaderStr,
    jlong colorSpacePtr, jint alphaType) {

    // Parse attributes
    std::vector<SkMeshSpecification::Attribute> attributes(attrCount);
    jint* attrData = env->GetIntArrayElements(attrDataArr, nullptr);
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
    env->ReleaseIntArrayElements(attrDataArr, attrData, 0);

    // Parse varyings
    std::vector<SkMeshSpecification::Varying> varyings(varyingCount);
    jint* varyingData = env->GetIntArrayElements(varyingDataArr, nullptr);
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
    env->ReleaseIntArrayElements(varyingDataArr, varyingData, 0);

    // Get shaders
    SkString vertexShader = skString(env, vertexShaderStr);
    SkString fragmentShader = skString(env, fragmentShaderStr);

    // Get color space
    sk_sp<SkColorSpace> colorSpace;
    if (colorSpacePtr != 0) {
        SkColorSpace* cs = reinterpret_cast<SkColorSpace*>(static_cast<uintptr_t>(colorSpacePtr));
        colorSpace = sk_ref_sp(cs);
    } else {
        colorSpace = SkColorSpace::MakeSRGBLinear();
    }

    // Create the specification
    SkMeshSpecification::Result result = SkMeshSpecification::Make(
        SkSpan<const SkMeshSpecification::Attribute>(attributes.data(), attributes.size()),
        static_cast<size_t>(vertexStride),
        SkSpan<const SkMeshSpecification::Varying>(varyings.data(), varyings.size()),
        vertexShader,
        fragmentShader,
        colorSpace,
        static_cast<SkAlphaType>(alphaType)
    );

    if (!result.error.isEmpty()) {
        env->ThrowNew(java::lang::RuntimeException::cls, result.error.c_str());
        return 0;
    }

    return ptrToJlong(result.specification.release());
}

extern "C" JNIEXPORT jint JNICALL Java_org_jetbrains_skia_MeshSpecificationKt__1nUniformSize(
    JNIEnv* env, jclass jclass, jlong ptr) {
    SkMeshSpecification* spec = jlongToPtr<SkMeshSpecification*>(ptr);
    return static_cast<jint>(spec->uniformSize());
}

extern "C" JNIEXPORT jint JNICALL Java_org_jetbrains_skia_MeshSpecificationKt__1nUniformCount(
    JNIEnv* env, jclass jclass, jlong ptr) {
    SkMeshSpecification* spec = jlongToPtr<SkMeshSpecification*>(ptr);
    return static_cast<jint>(spec->uniforms().size());
}

// Result functions are not needed for JVM (errors are thrown as exceptions)
// but we include stubs for consistency with the native API

extern "C" JNIEXPORT jlong JNICALL Java_org_jetbrains_skia_MeshSpecificationKt_MeshSpecification_1Result_1nGetPtr(
    JNIEnv* env, jclass jclass, jlong ptr) {
    // Not used on JVM
    return 0;
}

extern "C" JNIEXPORT jlong JNICALL Java_org_jetbrains_skia_MeshSpecificationKt_MeshSpecification_1Result_1nGetError(
    JNIEnv* env, jclass jclass, jlong ptr) {
    // Not used on JVM
    return 0;
}

extern "C" JNIEXPORT void JNICALL Java_org_jetbrains_skia_MeshSpecificationKt_MeshSpecification_1Result_1nDestroy(
    JNIEnv* env, jclass jclass, jlong ptr) {
    // Not used on JVM
}
