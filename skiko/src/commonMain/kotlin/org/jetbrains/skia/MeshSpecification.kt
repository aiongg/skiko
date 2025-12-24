package org.jetbrains.skia

import org.jetbrains.skia.impl.*
import org.jetbrains.skia.impl.Library.Companion.staticLoad

/**
 * Defines the vertex attributes, varyings, uniforms, and vertex/fragment shaders for a custom mesh.
 *
 * SkMeshSpecification is used with [Mesh] to enable custom mesh rendering with SkSL shaders.
 * The vertex shader receives vertex attributes and produces varyings plus a position.
 * The fragment shader receives the interpolated varyings and produces a color.
 */
class MeshSpecification internal constructor(ptr: NativePointer) : RefCnt(ptr) {

    /**
     * Types for vertex attributes.
     */
    enum class AttributeType {
        /** Single float */
        FLOAT,
        /** Two floats (e.g., position, texcoord) */
        FLOAT2,
        /** Three floats (e.g., position with Z, normal) */
        FLOAT3,
        /** Four floats (e.g., color, tangent) */
        FLOAT4,
        /** Four unsigned bytes normalized to 0..1 (e.g., color) */
        UBYTE4_UNORM
    }

    /**
     * Types for varyings passed from vertex to fragment shader.
     */
    enum class VaryingType {
        /** Single float */
        FLOAT,
        /** Two floats */
        FLOAT2,
        /** Three floats */
        FLOAT3,
        /** Four floats */
        FLOAT4
    }

    /**
     * Types for uniform variables.
     */
    enum class UniformType {
        FLOAT,
        FLOAT2,
        FLOAT3,
        FLOAT4,
        FLOAT2X2,
        FLOAT3X3,
        FLOAT4X4,
        INT,
        INT2,
        INT3,
        INT4
    }

    /**
     * Describes a single vertex attribute.
     *
     * @param type The data type of the attribute
     * @param offset Byte offset within the vertex data
     * @param name Name used in the vertex shader (must match exactly)
     */
    data class Attribute(
        val type: AttributeType,
        val offset: Int,
        val name: String
    )

    /**
     * Describes a varying passed from vertex to fragment shader.
     *
     * @param type The data type of the varying
     * @param name Name used in both shaders (must match exactly)
     */
    data class Varying(
        val type: VaryingType,
        val name: String
    )

    /**
     * Describes a uniform variable in the shaders.
     *
     * @param type The data type of the uniform
     * @param name Name used in the shaders
     * @param offset Byte offset within the uniform data block
     * @param count Number of elements (1 for non-arrays)
     * @param flags Additional flags
     */
    data class Uniform(
        val type: UniformType,
        val name: String,
        val offset: Int,
        val count: Int,
        val flags: Int
    ) {
        companion object {
            /** Flag indicating this uniform is a color and should be transformed to the destination color space */
            const val FLAGS_COLOR = 1
        }
    }

    companion object {
        /**
         * Creates a MeshSpecification with the given attributes, varyings, and shaders.
         *
         * The vertex shader must have this signature:
         * ```
         * Varyings main(const Attributes attrs) {
         *     Varyings v;
         *     v.position = ...;  // required: float2 position in local coordinates
         *     // set other varyings...
         *     return v;
         * }
         * ```
         *
         * The fragment shader must have this signature:
         * ```
         * float2 main(const Varyings varyings, out float4 color) {
         *     color = ...;  // output color (premultiplied alpha)
         *     return varyings.position;  // local position for sampling
         * }
         * ```
         *
         * @param attributes List of vertex attributes
         * @param vertexStride Size in bytes of each vertex
         * @param varyings List of varyings
         * @param vertexShader SkSL vertex shader source
         * @param fragmentShader SkSL fragment shader source
         * @param colorSpace Color space for the output (defaults to sRGB linear)
         * @param alphaType Alpha type (defaults to premultiplied)
         * @return The created MeshSpecification
         * @throws RuntimeException if shader compilation fails
         */
        fun make(
            attributes: List<Attribute>,
            vertexStride: Int,
            varyings: List<Varying>,
            vertexShader: String,
            fragmentShader: String,
            colorSpace: ColorSpace = ColorSpace.sRGBLinear,
            alphaType: ColorAlphaType = ColorAlphaType.PREMUL
        ): MeshSpecification {
            Stats.onNativeCall()

            // Pack attributes into arrays: [type, offset, nameLength, ...nameBytes] repeated
            val attrData = packAttributes(attributes)
            val varyingData = packVaryings(varyings)

            return try {
                interopScope {
                    val ptr = _nMake(
                        toInterop(attrData),
                        attrData.size,
                        attributes.size,
                        vertexStride,
                        toInterop(varyingData),
                        varyingData.size,
                        varyings.size,
                        toInterop(vertexShader),
                        toInterop(fragmentShader),
                        getPtr(colorSpace),
                        alphaType.ordinal
                    )
                    makeFromResultPtr(ptr)
                }
            } finally {
                reachabilityBarrier(colorSpace)
            }
        }

        private fun packAttributes(attributes: List<Attribute>): IntArray {
            // Each attribute: type(1) + offset(1) + nameLength(1) + name chars packed as ints
            val result = mutableListOf<Int>()
            for (attr in attributes) {
                result.add(attr.type.ordinal)
                result.add(attr.offset)
                result.add(attr.name.length)
                // Pack name characters
                for (c in attr.name) {
                    result.add(c.code)
                }
            }
            return result.toIntArray()
        }

        private fun packVaryings(varyings: List<Varying>): IntArray {
            // Each varying: type(1) + nameLength(1) + name chars packed as ints
            val result = mutableListOf<Int>()
            for (v in varyings) {
                result.add(v.type.ordinal)
                result.add(v.name.length)
                for (c in v.name) {
                    result.add(c.code)
                }
            }
            return result.toIntArray()
        }

        init {
            staticLoad()
        }
    }

    /**
     * Total size in bytes required for uniform data.
     */
    val uniformSize: Int
        get() = try {
            Stats.onNativeCall()
            _nUniformSize(_ptr)
        } finally {
            reachabilityBarrier(this)
        }

    /**
     * Number of uniforms defined in the shaders.
     */
    val uniformCount: Int
        get() = try {
            Stats.onNativeCall()
            _nUniformCount(_ptr)
        } finally {
            reachabilityBarrier(this)
        }
}

// Platform-specific factory method that handles Result struct differences
internal expect fun MeshSpecification.Companion.makeFromResultPtr(ptr: NativePointer): MeshSpecification

@ExternalSymbolName("org_jetbrains_skia_MeshSpecification__1nMake")
private external fun _nMake(
    attrData: InteropPointer,
    attrDataSize: Int,
    attrCount: Int,
    vertexStride: Int,
    varyingData: InteropPointer,
    varyingDataSize: Int,
    varyingCount: Int,
    vertexShader: InteropPointer,
    fragmentShader: InteropPointer,
    colorSpacePtr: NativePointer,
    alphaType: Int
): NativePointer

@ExternalSymbolName("org_jetbrains_skia_MeshSpecification__1nUniformSize")
private external fun _nUniformSize(ptr: NativePointer): Int

@ExternalSymbolName("org_jetbrains_skia_MeshSpecification__1nUniformCount")
private external fun _nUniformCount(ptr: NativePointer): Int

// Result helper functions (used by native/JS targets)
@ExternalSymbolName("org_jetbrains_skia_MeshSpecification__1Result_nGetPtr")
internal external fun MeshSpecification_Result_nGetPtr(ptr: NativePointer): NativePointer

@ExternalSymbolName("org_jetbrains_skia_MeshSpecification__1Result_nGetError")
internal external fun MeshSpecification_Result_nGetError(ptr: NativePointer): NativePointer

@ExternalSymbolName("org_jetbrains_skia_MeshSpecification__1Result_nDestroy")
internal external fun MeshSpecification_Result_nDestroy(ptr: NativePointer)
