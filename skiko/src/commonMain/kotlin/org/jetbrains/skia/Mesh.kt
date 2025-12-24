package org.jetbrains.skia

import org.jetbrains.skia.impl.*
import org.jetbrains.skia.impl.Library.Companion.staticLoad

/**
 * A mesh object that can be drawn with custom vertex and fragment shaders.
 *
 * A Mesh combines a [MeshSpecification] (which defines the shaders and vertex format)
 * with actual vertex data and optional index data. It can be drawn to a canvas using
 * [Canvas.drawMesh].
 *
 * Uniforms can be set after mesh creation using the various `setFloatUniform` and
 * `setIntUniform` methods.
 */
class Mesh internal constructor(ptr: NativePointer) : Managed(ptr, _FinalizerHolder.PTR) {

    /**
     * Primitive mode for mesh rendering.
     */
    enum class Mode {
        /** Each 3 vertices form a triangle */
        TRIANGLES,
        /** Vertices form a triangle strip */
        TRIANGLE_STRIP
    }

    /**
     * Creates a non-indexed mesh.
     *
     * @param meshSpec The mesh specification defining shaders and vertex format
     * @param mode Primitive rendering mode (TRIANGLES or TRIANGLE_STRIP)
     * @param vertexBuffer Raw vertex data (must match the format defined in meshSpec)
     * @param vertexCount Number of vertices in the buffer
     * @param bounds Bounding box of the mesh in local coordinates
     * @throws IllegalArgumentException if mesh creation fails
     */
    constructor(
        meshSpec: MeshSpecification,
        mode: Mode,
        vertexBuffer: Data,
        vertexCount: Int,
        bounds: Rect
    ) : this(
        try {
            Stats.onNativeCall()
            _nMake(
                getPtr(meshSpec),
                mode.ordinal,
                getPtr(vertexBuffer),
                vertexCount,
                bounds.left, bounds.top, bounds.right, bounds.bottom
            )
        } finally {
            reachabilityBarrier(meshSpec)
            reachabilityBarrier(vertexBuffer)
        }
    )

    /**
     * Creates an indexed mesh.
     *
     * @param meshSpec The mesh specification defining shaders and vertex format
     * @param mode Primitive rendering mode (TRIANGLES or TRIANGLE_STRIP)
     * @param vertexBuffer Raw vertex data (must match the format defined in meshSpec)
     * @param vertexCount Number of vertices in the buffer
     * @param indexBuffer Index data (16-bit unsigned indices)
     * @param bounds Bounding box of the mesh in local coordinates
     * @throws IllegalArgumentException if mesh creation fails
     */
    constructor(
        meshSpec: MeshSpecification,
        mode: Mode,
        vertexBuffer: Data,
        vertexCount: Int,
        indexBuffer: Data,
        bounds: Rect
    ) : this(
        try {
            Stats.onNativeCall()
            _nMakeIndexed(
                getPtr(meshSpec),
                mode.ordinal,
                getPtr(vertexBuffer),
                vertexCount,
                getPtr(indexBuffer),
                indexBuffer.size.toInt() / 2,  // indexCount = buffer size / 2 bytes per index
                bounds.left, bounds.top, bounds.right, bounds.bottom
            )
        } finally {
            reachabilityBarrier(meshSpec)
            reachabilityBarrier(vertexBuffer)
            reachabilityBarrier(indexBuffer)
        }
    )

    /**
     * Sets a float uniform value.
     *
     * @param uniformName name matching the uniform declared in the shader
     * @param value float value
     * @throws IllegalArgumentException if uniform not found or type mismatch
     */
    fun setFloatUniform(uniformName: String, value: Float) {
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateFloatUniforms(_ptr, toInterop(uniformName), value, 0f, 0f, 0f, 1)
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    /**
     * Sets a vec2 uniform value.
     *
     * @param uniformName name matching the uniform declared in the shader
     * @param value1 first float value
     * @param value2 second float value
     * @throws IllegalArgumentException if uniform not found or type mismatch
     */
    fun setFloatUniform(uniformName: String, value1: Float, value2: Float) {
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateFloatUniforms(_ptr, toInterop(uniformName), value1, value2, 0f, 0f, 2)
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    /**
     * Sets a vec3 uniform value.
     *
     * @param uniformName name matching the uniform declared in the shader
     * @param value1 first float value
     * @param value2 second float value
     * @param value3 third float value
     * @throws IllegalArgumentException if uniform not found or type mismatch
     */
    fun setFloatUniform(uniformName: String, value1: Float, value2: Float, value3: Float) {
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateFloatUniforms(_ptr, toInterop(uniformName), value1, value2, value3, 0f, 3)
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    /**
     * Sets a vec4 uniform value.
     *
     * @param uniformName name matching the uniform declared in the shader
     * @param value1 first float value
     * @param value2 second float value
     * @param value3 third float value
     * @param value4 fourth float value
     * @throws IllegalArgumentException if uniform not found or type mismatch
     */
    fun setFloatUniform(uniformName: String, value1: Float, value2: Float, value3: Float, value4: Float) {
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateFloatUniforms(_ptr, toInterop(uniformName), value1, value2, value3, value4, 4)
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    /**
     * Sets a float array uniform value.
     *
     * @param uniformName name matching the uniform declared in the shader
     * @param values float array
     * @throws IllegalArgumentException if uniform not found or type mismatch
     */
    fun setFloatUniform(uniformName: String, values: FloatArray) {
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateFloatArrayUniform(_ptr, toInterop(uniformName), toInterop(values), values.size)
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    /**
     * Sets an int uniform value.
     *
     * @param uniformName name matching the uniform declared in the shader
     * @param value int value
     * @throws IllegalArgumentException if uniform not found or type mismatch
     */
    fun setIntUniform(uniformName: String, value: Int) {
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateIntUniforms(_ptr, toInterop(uniformName), value, 0, 0, 0, 1)
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    /**
     * Sets an ivec2 uniform value.
     *
     * @param uniformName name matching the uniform declared in the shader
     * @param value1 first int value
     * @param value2 second int value
     * @throws IllegalArgumentException if uniform not found or type mismatch
     */
    fun setIntUniform(uniformName: String, value1: Int, value2: Int) {
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateIntUniforms(_ptr, toInterop(uniformName), value1, value2, 0, 0, 2)
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    /**
     * Sets an ivec3 uniform value.
     *
     * @param uniformName name matching the uniform declared in the shader
     * @param value1 first int value
     * @param value2 second int value
     * @param value3 third int value
     * @throws IllegalArgumentException if uniform not found or type mismatch
     */
    fun setIntUniform(uniformName: String, value1: Int, value2: Int, value3: Int) {
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateIntUniforms(_ptr, toInterop(uniformName), value1, value2, value3, 0, 3)
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    /**
     * Sets an ivec4 uniform value.
     *
     * @param uniformName name matching the uniform declared in the shader
     * @param value1 first int value
     * @param value2 second int value
     * @param value3 third int value
     * @param value4 fourth int value
     * @throws IllegalArgumentException if uniform not found or type mismatch
     */
    fun setIntUniform(uniformName: String, value1: Int, value2: Int, value3: Int, value4: Int) {
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateIntUniforms(_ptr, toInterop(uniformName), value1, value2, value3, value4, 4)
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    /**
     * Sets an int array uniform value.
     *
     * @param uniformName name matching the uniform declared in the shader
     * @param values int array
     * @throws IllegalArgumentException if uniform not found or type mismatch
     */
    fun setIntUniform(uniformName: String, values: IntArray) {
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateIntArrayUniform(_ptr, toInterop(uniformName), toInterop(values), values.size)
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    /**
     * Sets a color uniform value from an ARGB int.
     * The color will be converted to the shader's output colorspace.
     *
     * @param uniformName name matching the color uniform declared in the shader
     * @param color ARGB color int (e.g., 0xFFFF0000 for red)
     * @throws IllegalArgumentException if uniform not found or not a color uniform
     */
    fun setColorUniform(uniformName: String, color: Int) {
        // Convert ARGB int to float components (sRGB)
        val a = ((color shr 24) and 0xFF) / 255f
        val r = ((color shr 16) and 0xFF) / 255f
        val g = ((color shr 8) and 0xFF) / 255f
        val b = (color and 0xFF) / 255f
        setColorUniform(uniformName, floatArrayOf(r, g, b, a))
    }

    /**
     * Sets a color uniform value from a Color4f.
     * The color will be converted to the shader's output colorspace.
     *
     * @param uniformName name matching the color uniform declared in the shader
     * @param color Color4f value
     * @throws IllegalArgumentException if uniform not found or not a color uniform
     */
    fun setColorUniform(uniformName: String, color: Color4f) {
        setColorUniform(uniformName, floatArrayOf(color.r, color.g, color.b, color.a))
    }

    /**
     * Sets a color uniform value from float components.
     * The color will be converted to the shader's output colorspace.
     *
     * @param uniformName name matching the color uniform declared in the shader
     * @param colorComponents RGBA float array (length 4)
     * @throws IllegalArgumentException if uniform not found or not a color uniform
     */
    fun setColorUniform(uniformName: String, colorComponents: FloatArray) {
        require(colorComponents.size == 4) { "Color must have 4 components (RGBA)" }
        Stats.onNativeCall()
        try {
            interopScope {
                _nUpdateColorUniform(_ptr, toInterop(uniformName), toInterop(colorComponents))
            }
        } finally {
            reachabilityBarrier(this)
        }
    }

    companion object {
        init {
            staticLoad()
        }
    }

    private object _FinalizerHolder {
        val PTR = Mesh_nGetFinalizer()
    }
}

@ExternalSymbolName("org_jetbrains_skia_Mesh__1nGetFinalizer")
private external fun Mesh_nGetFinalizer(): NativePointer

@ExternalSymbolName("org_jetbrains_skia_Mesh__1nMake")
private external fun _nMake(
    specPtr: NativePointer,
    mode: Int,
    vertexBufferPtr: NativePointer,
    vertexCount: Int,
    boundsLeft: Float, boundsTop: Float, boundsRight: Float, boundsBottom: Float
): NativePointer

@ExternalSymbolName("org_jetbrains_skia_Mesh__1nMakeIndexed")
private external fun _nMakeIndexed(
    specPtr: NativePointer,
    mode: Int,
    vertexBufferPtr: NativePointer,
    vertexCount: Int,
    indexBufferPtr: NativePointer,
    indexCount: Int,
    boundsLeft: Float, boundsTop: Float, boundsRight: Float, boundsBottom: Float
): NativePointer

@ExternalSymbolName("org_jetbrains_skia_Mesh__1nUpdateFloatUniforms")
private external fun _nUpdateFloatUniforms(
    ptr: NativePointer,
    uniformName: InteropPointer,
    value1: Float, value2: Float, value3: Float, value4: Float,
    count: Int
)

@ExternalSymbolName("org_jetbrains_skia_Mesh__1nUpdateFloatArrayUniform")
private external fun _nUpdateFloatArrayUniform(
    ptr: NativePointer,
    uniformName: InteropPointer,
    values: InteropPointer,
    count: Int
)

@ExternalSymbolName("org_jetbrains_skia_Mesh__1nUpdateIntUniforms")
private external fun _nUpdateIntUniforms(
    ptr: NativePointer,
    uniformName: InteropPointer,
    value1: Int, value2: Int, value3: Int, value4: Int,
    count: Int
)

@ExternalSymbolName("org_jetbrains_skia_Mesh__1nUpdateIntArrayUniform")
private external fun _nUpdateIntArrayUniform(
    ptr: NativePointer,
    uniformName: InteropPointer,
    values: InteropPointer,
    count: Int
)

@ExternalSymbolName("org_jetbrains_skia_Mesh__1nUpdateColorUniform")
private external fun _nUpdateColorUniform(
    ptr: NativePointer,
    uniformName: InteropPointer,
    colorComponents: InteropPointer
)
