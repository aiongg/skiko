#include <jni.h>
#include <vector>
#include <memory>
#include <string>
#include "SkMesh.h"
#include "SkData.h"
#include "include/gpu/ganesh/SkMeshGanesh.h"
#include "interop.hh"

class MeshUniformBuilder {
public:
    struct MeshUniform {
        template <typename T>
        std::enable_if_t<std::is_trivially_copyable<T>::value, bool> set(const T val[], int count) {
            if (!fVar) {
                return false;
            } else if (sizeof(T) * count != fVar->sizeInBytes()) {
                return false;
            } else {
                void* dst = reinterpret_cast<void*>(
                        reinterpret_cast<uint8_t*>(fOwner->writableUniformData()) + fVar->offset);
                memcpy(dst, val, sizeof(T) * count);
                return true;
            }
        }

        MeshUniformBuilder* fOwner;
        const SkRuntimeEffect::Uniform* fVar;
    };

    MeshUniform uniform(std::string_view name) {
        return {this, fMeshSpec->findUniform(name)};
    }

    explicit MeshUniformBuilder(sk_sp<SkMeshSpecification> meshSpec)
            : fMeshSpec(std::move(meshSpec)) {
        fUniforms = SkData::MakeZeroInitialized(fMeshSpec->uniformSize());
    }

    sk_sp<const SkData> uniformData() const { return fUniforms; }

    sk_sp<SkMeshSpecification> meshSpec() const { return fMeshSpec; }

private:
    void* writableUniformData() {
        if (!fUniforms->unique()) {
            fUniforms = SkData::MakeWithCopy(fUniforms->data(), fUniforms->size());
        }
        return fUniforms->writable_data();
    }

    sk_sp<SkMeshSpecification> fMeshSpec;
    sk_sp<SkData> fUniforms;
};

class MeshBufferData {
public:
    MeshBufferData(std::vector<uint8_t> vertexData, int32_t vertexCount,
                   std::vector<uint8_t> indexData, int32_t indexCount)
            : mVertexCount(vertexCount)
            , mIndexCount(indexCount)
            , mVertexData(std::move(vertexData))
            , mIndexData(std::move(indexData)) {}

    sk_sp<SkMesh::VertexBuffer> refVertexBuffer() const {
        if (!mVertexBuffer) {
            mVertexBuffer = SkMeshes::MakeVertexBuffer(mVertexData.data(), mVertexData.size());
        }
        return mVertexBuffer;
    }

    sk_sp<SkMesh::IndexBuffer> refIndexBuffer() const {
        if (!mIndexBuffer && mIndexCount > 0) {
            mIndexBuffer = SkMeshes::MakeIndexBuffer(mIndexData.data(), mIndexData.size());
        }
        return mIndexBuffer;
    }

    int32_t vertexCount() const { return mVertexCount; }
    int32_t indexCount() const { return mIndexCount; }

private:
    mutable sk_sp<SkMesh::VertexBuffer> mVertexBuffer;
    mutable sk_sp<SkMesh::IndexBuffer> mIndexBuffer;
    int32_t mVertexCount = 0;
    int32_t mIndexCount = 0;
    std::vector<uint8_t> mVertexData;
    std::vector<uint8_t> mIndexData;
};

class MeshWrapper {
public:
    MeshWrapper(sk_sp<SkMeshSpecification> meshSpec, SkMesh::Mode mode,
                std::vector<uint8_t> vertexData, int32_t vertexCount,
                const SkRect& bounds)
            : MeshWrapper(std::move(meshSpec), mode, std::move(vertexData), vertexCount,
                          {}, 0, bounds) {}

    MeshWrapper(sk_sp<SkMeshSpecification> meshSpec, SkMesh::Mode mode,
                std::vector<uint8_t> vertexData, int32_t vertexCount,
                std::vector<uint8_t> indexData, int32_t indexCount,
                const SkRect& bounds)
            : mMode(mode)
            , mBufferData(std::make_shared<MeshBufferData>(
                    std::move(vertexData), vertexCount,
                    std::move(indexData), indexCount))
            , mUniformBuilder(meshSpec)
            , mBounds(bounds) {}

    MeshUniformBuilder* uniformBuilder() { return &mUniformBuilder; }

    SkMesh makeSkMesh() const {
        const MeshBufferData& d = *mBufferData;
        sk_sp<const SkData> uniforms = mUniformBuilder.uniformData();

        if (d.indexCount() != 0) {
            auto vb = d.refVertexBuffer();
            auto ib = d.refIndexBuffer();
            auto spec = mUniformBuilder.meshSpec();
            auto result = SkMesh::MakeIndexed(
                    spec,
                    mMode,
                    vb,
                    d.vertexCount(),
                    0,
                    ib,
                    d.indexCount(),
                    0,
                    uniforms,
                    SkSpan<SkMesh::ChildPtr>(),
                    mBounds);
            return std::move(result.mesh);
        }

        auto vb = d.refVertexBuffer();
        auto spec = mUniformBuilder.meshSpec();
        auto result = SkMesh::Make(
                spec,
                mMode,
                vb,
                d.vertexCount(),
                0,
                uniforms,
                SkSpan<SkMesh::ChildPtr>(),
                mBounds);
        return std::move(result.mesh);
    }

private:
    SkMesh::Mode mMode;
    std::shared_ptr<MeshBufferData> mBufferData;
    MeshUniformBuilder mUniformBuilder;
    SkRect mBounds;
};

static void deleteMeshWrapper(MeshWrapper* wrapper) {
    delete wrapper;
}

static bool isIntUniformType(SkRuntimeEffect::Uniform::Type type) {
    switch (type) {
        case SkRuntimeEffect::Uniform::Type::kFloat:
        case SkRuntimeEffect::Uniform::Type::kFloat2:
        case SkRuntimeEffect::Uniform::Type::kFloat3:
        case SkRuntimeEffect::Uniform::Type::kFloat4:
        case SkRuntimeEffect::Uniform::Type::kFloat2x2:
        case SkRuntimeEffect::Uniform::Type::kFloat3x3:
        case SkRuntimeEffect::Uniform::Type::kFloat4x4:
            return false;
        case SkRuntimeEffect::Uniform::Type::kInt:
        case SkRuntimeEffect::Uniform::Type::kInt2:
        case SkRuntimeEffect::Uniform::Type::kInt3:
        case SkRuntimeEffect::Uniform::Type::kInt4:
            return true;
    }
    return false;
}

SkMesh MeshWrapper_makeSkMesh(MeshWrapper* wrapper) {
    return wrapper->makeSkMesh();
}

extern "C" JNIEXPORT jlong JNICALL Java_org_jetbrains_skia_MeshKt_Mesh_1nGetFinalizer(
    JNIEnv* env, jclass jclass) {
    return static_cast<jlong>(reinterpret_cast<uintptr_t>(&deleteMeshWrapper));
}

extern "C" JNIEXPORT jlong JNICALL Java_org_jetbrains_skia_MeshKt__1nMake(
    JNIEnv* env, jclass jclass,
    jlong specPtr, jint mode,
    jlong vertexBufferPtr, jint vertexCount,
    jfloat boundsLeft, jfloat boundsTop, jfloat boundsRight, jfloat boundsBottom) {

    SkMeshSpecification* spec = jlongToPtr<SkMeshSpecification*>(specPtr);
    SkData* vertexData = jlongToPtr<SkData*>(vertexBufferPtr);

    std::vector<uint8_t> vertexBuffer(
            static_cast<const uint8_t*>(vertexData->data()),
            static_cast<const uint8_t*>(vertexData->data()) + vertexData->size());

    SkRect bounds = SkRect::MakeLTRB(boundsLeft, boundsTop, boundsRight, boundsBottom);

    MeshWrapper* wrapper = new MeshWrapper(
            sk_ref_sp(spec),
            static_cast<SkMesh::Mode>(mode),
            std::move(vertexBuffer),
            vertexCount,
            bounds);

    return ptrToJlong(wrapper);
}

extern "C" JNIEXPORT jlong JNICALL Java_org_jetbrains_skia_MeshKt__1nMakeIndexed(
    JNIEnv* env, jclass jclass,
    jlong specPtr, jint mode,
    jlong vertexBufferPtr, jint vertexCount,
    jlong indexBufferPtr, jint indexCount,
    jfloat boundsLeft, jfloat boundsTop, jfloat boundsRight, jfloat boundsBottom) {

    SkMeshSpecification* spec = jlongToPtr<SkMeshSpecification*>(specPtr);
    SkData* vertexData = jlongToPtr<SkData*>(vertexBufferPtr);
    SkData* indexData = jlongToPtr<SkData*>(indexBufferPtr);

    std::vector<uint8_t> vertexBuffer(
            static_cast<const uint8_t*>(vertexData->data()),
            static_cast<const uint8_t*>(vertexData->data()) + vertexData->size());

    std::vector<uint8_t> indexBuffer(
            static_cast<const uint8_t*>(indexData->data()),
            static_cast<const uint8_t*>(indexData->data()) + indexData->size());

    SkRect bounds = SkRect::MakeLTRB(boundsLeft, boundsTop, boundsRight, boundsBottom);

    MeshWrapper* wrapper = new MeshWrapper(
            sk_ref_sp(spec),
            static_cast<SkMesh::Mode>(mode),
            std::move(vertexBuffer),
            vertexCount,
            std::move(indexBuffer),
            indexCount,
            bounds);

    return ptrToJlong(wrapper);
}

extern "C" JNIEXPORT void JNICALL Java_org_jetbrains_skia_MeshKt__1nUpdateFloatUniforms(
    JNIEnv* env, jclass jclass,
    jlong ptr, jstring uniformNameStr,
    jfloat value1, jfloat value2, jfloat value3, jfloat value4,
    jint count) {

    MeshWrapper* wrapper = jlongToPtr<MeshWrapper*>(ptr);
    SkString uniformName = skString(env, uniformNameStr);

    MeshUniformBuilder::MeshUniform uniform = wrapper->uniformBuilder()->uniform(uniformName.c_str());

    if (uniform.fVar == nullptr) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      ("Unable to find uniform named: " + std::string(uniformName.c_str())).c_str());
        return;
    }

    if (isIntUniformType(uniform.fVar->type)) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      "Attempting to set int uniform using setFloatUniform");
        return;
    }

    const float values[4] = {value1, value2, value3, value4};
    if (!uniform.set<float>(values, count)) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      "Uniform size mismatch");
    }
}

extern "C" JNIEXPORT void JNICALL Java_org_jetbrains_skia_MeshKt__1nUpdateFloatArrayUniform(
    JNIEnv* env, jclass jclass,
    jlong ptr, jstring uniformNameStr,
    jfloatArray valuesArr, jint count) {

    MeshWrapper* wrapper = jlongToPtr<MeshWrapper*>(ptr);
    SkString uniformName = skString(env, uniformNameStr);

    MeshUniformBuilder::MeshUniform uniform = wrapper->uniformBuilder()->uniform(uniformName.c_str());

    if (uniform.fVar == nullptr) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      ("Unable to find uniform named: " + std::string(uniformName.c_str())).c_str());
        return;
    }

    if (isIntUniformType(uniform.fVar->type)) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      "Attempting to set int uniform using setFloatUniform");
        return;
    }

    jfloat* values = env->GetFloatArrayElements(valuesArr, nullptr);
    bool success = uniform.set<float>(values, count);
    env->ReleaseFloatArrayElements(valuesArr, values, 0);

    if (!success) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      "Uniform size mismatch");
    }
}

extern "C" JNIEXPORT void JNICALL Java_org_jetbrains_skia_MeshKt__1nUpdateIntUniforms(
    JNIEnv* env, jclass jclass,
    jlong ptr, jstring uniformNameStr,
    jint value1, jint value2, jint value3, jint value4,
    jint count) {

    MeshWrapper* wrapper = jlongToPtr<MeshWrapper*>(ptr);
    SkString uniformName = skString(env, uniformNameStr);

    MeshUniformBuilder::MeshUniform uniform = wrapper->uniformBuilder()->uniform(uniformName.c_str());

    if (uniform.fVar == nullptr) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      ("Unable to find uniform named: " + std::string(uniformName.c_str())).c_str());
        return;
    }

    if (!isIntUniformType(uniform.fVar->type)) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      "Attempting to set non-int uniform using setIntUniform");
        return;
    }

    const int values[4] = {value1, value2, value3, value4};
    if (!uniform.set<int>(values, count)) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      "Uniform size mismatch");
    }
}

extern "C" JNIEXPORT void JNICALL Java_org_jetbrains_skia_MeshKt__1nUpdateIntArrayUniform(
    JNIEnv* env, jclass jclass,
    jlong ptr, jstring uniformNameStr,
    jintArray valuesArr, jint count) {

    MeshWrapper* wrapper = jlongToPtr<MeshWrapper*>(ptr);
    SkString uniformName = skString(env, uniformNameStr);

    MeshUniformBuilder::MeshUniform uniform = wrapper->uniformBuilder()->uniform(uniformName.c_str());

    if (uniform.fVar == nullptr) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      ("Unable to find uniform named: " + std::string(uniformName.c_str())).c_str());
        return;
    }

    if (!isIntUniformType(uniform.fVar->type)) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      "Attempting to set non-int uniform using setIntUniform");
        return;
    }

    jint* values = env->GetIntArrayElements(valuesArr, nullptr);
    bool success = uniform.set<int>(values, count);
    env->ReleaseIntArrayElements(valuesArr, values, 0);

    if (!success) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      "Uniform size mismatch");
    }
}

extern "C" JNIEXPORT void JNICALL Java_org_jetbrains_skia_MeshKt__1nUpdateColorUniform(
    JNIEnv* env, jclass jclass,
    jlong ptr, jstring uniformNameStr,
    jfloatArray colorArr) {

    MeshWrapper* wrapper = jlongToPtr<MeshWrapper*>(ptr);
    SkString uniformName = skString(env, uniformNameStr);

    MeshUniformBuilder::MeshUniform uniform = wrapper->uniformBuilder()->uniform(uniformName.c_str());

    if (uniform.fVar == nullptr) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      ("Unable to find uniform named: " + std::string(uniformName.c_str())).c_str());
        return;
    }

    if ((uniform.fVar->flags & SkRuntimeEffect::Uniform::kColor_Flag) == 0) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      "Attempting to set non-color uniform using setColorUniform");
        return;
    }

    jfloat* color = env->GetFloatArrayElements(colorArr, nullptr);
    bool success = uniform.set<float>(color, 4);
    env->ReleaseFloatArrayElements(colorArr, color, 0);

    if (!success) {
        env->ThrowNew(java::lang::RuntimeException::cls,
                      "Uniform size mismatch");
    }
}
