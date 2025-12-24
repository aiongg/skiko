#include <vector>
#include <memory>
#include "SkMesh.h"
#include "SkData.h"
#include "include/gpu/ganesh/SkMeshGanesh.h"
#include "common.h"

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

SKIKO_EXPORT KNativePointer org_jetbrains_skia_Mesh__1nGetFinalizer() {
    return reinterpret_cast<KNativePointer>(&deleteMeshWrapper);
}

SKIKO_EXPORT KNativePointer org_jetbrains_skia_Mesh__1nMake(
    KNativePointer specPtr, KInt mode,
    KNativePointer vertexBufferPtr, KInt vertexCount,
    KFloat boundsLeft, KFloat boundsTop, KFloat boundsRight, KFloat boundsBottom) {

    SkMeshSpecification* spec = reinterpret_cast<SkMeshSpecification*>(specPtr);
    SkData* vertexData = reinterpret_cast<SkData*>(vertexBufferPtr);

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

    return reinterpret_cast<KNativePointer>(wrapper);
}

SKIKO_EXPORT KNativePointer org_jetbrains_skia_Mesh__1nMakeIndexed(
    KNativePointer specPtr, KInt mode,
    KNativePointer vertexBufferPtr, KInt vertexCount,
    KNativePointer indexBufferPtr, KInt indexCount,
    KFloat boundsLeft, KFloat boundsTop, KFloat boundsRight, KFloat boundsBottom) {

    SkMeshSpecification* spec = reinterpret_cast<SkMeshSpecification*>(specPtr);
    SkData* vertexData = reinterpret_cast<SkData*>(vertexBufferPtr);
    SkData* indexData = reinterpret_cast<SkData*>(indexBufferPtr);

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

    return reinterpret_cast<KNativePointer>(wrapper);
}

SKIKO_EXPORT void org_jetbrains_skia_Mesh__1nUpdateFloatUniforms(
    KNativePointer ptr, KInteropPointer uniformNameStr,
    KFloat value1, KFloat value2, KFloat value3, KFloat value4,
    KInt count) {

    MeshWrapper* wrapper = reinterpret_cast<MeshWrapper*>(ptr);
    MeshUniformBuilder::MeshUniform uniform = wrapper->uniformBuilder()->uniform(reinterpret_cast<char*>(uniformNameStr));

    if (uniform.fVar == nullptr) {
        // TODO: throw exception on native targets
        return;
    }

    if (isIntUniformType(uniform.fVar->type)) {
        return;
    }

    const float values[4] = {value1, value2, value3, value4};
    uniform.set<float>(values, count);
}

SKIKO_EXPORT void org_jetbrains_skia_Mesh__1nUpdateFloatArrayUniform(
    KNativePointer ptr, KInteropPointer uniformNameStr,
    KInteropPointer valuesPtr, KInt count) {

    MeshWrapper* wrapper = reinterpret_cast<MeshWrapper*>(ptr);
    MeshUniformBuilder::MeshUniform uniform = wrapper->uniformBuilder()->uniform(reinterpret_cast<char*>(uniformNameStr));

    if (uniform.fVar == nullptr) {
        return;
    }

    if (isIntUniformType(uniform.fVar->type)) {
        return;
    }

    float* values = reinterpret_cast<float*>(valuesPtr);
    uniform.set<float>(values, count);
}

SKIKO_EXPORT void org_jetbrains_skia_Mesh__1nUpdateIntUniforms(
    KNativePointer ptr, KInteropPointer uniformNameStr,
    KInt value1, KInt value2, KInt value3, KInt value4,
    KInt count) {

    MeshWrapper* wrapper = reinterpret_cast<MeshWrapper*>(ptr);
    MeshUniformBuilder::MeshUniform uniform = wrapper->uniformBuilder()->uniform(reinterpret_cast<char*>(uniformNameStr));

    if (uniform.fVar == nullptr) {
        return;
    }

    if (!isIntUniformType(uniform.fVar->type)) {
        return;
    }

    const int values[4] = {value1, value2, value3, value4};
    uniform.set<int>(values, count);
}

SKIKO_EXPORT void org_jetbrains_skia_Mesh__1nUpdateIntArrayUniform(
    KNativePointer ptr, KInteropPointer uniformNameStr,
    KInteropPointer valuesPtr, KInt count) {

    MeshWrapper* wrapper = reinterpret_cast<MeshWrapper*>(ptr);
    MeshUniformBuilder::MeshUniform uniform = wrapper->uniformBuilder()->uniform(reinterpret_cast<char*>(uniformNameStr));

    if (uniform.fVar == nullptr) {
        return;
    }

    if (!isIntUniformType(uniform.fVar->type)) {
        return;
    }

    int* values = reinterpret_cast<int*>(valuesPtr);
    uniform.set<int>(values, count);
}

SKIKO_EXPORT void org_jetbrains_skia_Mesh__1nUpdateColorUniform(
    KNativePointer ptr, KInteropPointer uniformNameStr,
    KInteropPointer colorPtr) {

    MeshWrapper* wrapper = reinterpret_cast<MeshWrapper*>(ptr);
    MeshUniformBuilder::MeshUniform uniform = wrapper->uniformBuilder()->uniform(reinterpret_cast<char*>(uniformNameStr));

    if (uniform.fVar == nullptr) {
        return;
    }

    if ((uniform.fVar->flags & SkRuntimeEffect::Uniform::kColor_Flag) == 0) {
        return;
    }

    float* color = reinterpret_cast<float*>(colorPtr);
    uniform.set<float>(color, 4);
}

SkMesh MeshWrapper_makeSkMesh(MeshWrapper* wrapper) {
    return wrapper->makeSkMesh();
}
