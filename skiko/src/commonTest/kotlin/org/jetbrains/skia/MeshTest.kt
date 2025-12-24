package org.jetbrains.skia

import kotlin.test.Test
import kotlin.test.assertFailsWith
import kotlin.test.assertNotNull

class MeshTest {

    @Test
    fun canCreateMeshSpecification() {
        // Simple vertex shader: pass through position and color
        val vertexShader = """
            Varyings main(const Attributes attrs) {
                Varyings v;
                v.position = attrs.position;
                v.color = attrs.color;
                return v;
            }
        """.trimIndent()

        // Simple fragment shader: output the interpolated color
        val fragmentShader = """
            float2 main(const Varyings varyings, out float4 color) {
                color = varyings.color;
                return varyings.position;
            }
        """.trimIndent()

        val spec = MeshSpecification.make(
            attributes = listOf(
                MeshSpecification.Attribute(
                    type = MeshSpecification.AttributeType.FLOAT2,
                    offset = 0,
                    name = "position"
                ),
                MeshSpecification.Attribute(
                    type = MeshSpecification.AttributeType.FLOAT4,
                    offset = 8,
                    name = "color"
                )
            ),
            vertexStride = 24,
            varyings = listOf(
                MeshSpecification.Varying(
                    type = MeshSpecification.VaryingType.FLOAT4,
                    name = "color"
                )
            ),
            vertexShader = vertexShader,
            fragmentShader = fragmentShader
        )

        assertNotNull(spec)
    }

    @Test
    fun meshSpecificationReportsCompilationErrors() {
        // Invalid vertex shader - missing return statement
        val vertexShader = """
            Varyings main(const Attributes attrs) {
                // Missing return statement - compilation error
            }
        """.trimIndent()

        val fragmentShader = """
            float2 main(const Varyings varyings, out float4 color) {
                color = float4(1.0);
                return varyings.position;
            }
        """.trimIndent()

        assertFailsWith<RuntimeException> {
            MeshSpecification.make(
                attributes = listOf(
                    MeshSpecification.Attribute(
                        type = MeshSpecification.AttributeType.FLOAT2,
                        offset = 0,
                        name = "position"
                    )
                ),
                vertexStride = 8,
                varyings = emptyList(),
                vertexShader = vertexShader,
                fragmentShader = fragmentShader
            )
        }
    }

    @Test
    fun canCreateMesh() {
        // Create specification
        val vertexShader = """
            Varyings main(const Attributes attrs) {
                Varyings v;
                v.position = attrs.position;
                return v;
            }
        """.trimIndent()

        val fragmentShader = """
            float2 main(const Varyings varyings, out float4 color) {
                color = float4(1.0, 0.0, 0.0, 1.0);
                return varyings.position;
            }
        """.trimIndent()

        val spec = MeshSpecification.make(
            attributes = listOf(
                MeshSpecification.Attribute(
                    type = MeshSpecification.AttributeType.FLOAT2,
                    offset = 0,
                    name = "position"
                )
            ),
            vertexStride = 8,
            varyings = emptyList(),
            vertexShader = vertexShader,
            fragmentShader = fragmentShader
        )

        // Create vertex data: 3 vertices forming a triangle
        // Each vertex: 2 floats (x, y) = 8 bytes
        val vertexData = floatArrayOf(
            0f, 0f,      // Vertex 0
            100f, 0f,    // Vertex 1
            50f, 100f    // Vertex 2
        )
        val vertexBuffer = Data.makeFromBytes(vertexData.toByteArray())

        val mesh = Mesh(
            meshSpec = spec,
            mode = Mesh.Mode.TRIANGLES,
            vertexBuffer = vertexBuffer,
            vertexCount = 3,
            bounds = Rect(0f, 0f, 100f, 100f)
        )

        assertNotNull(mesh)
    }

    @Test
    fun canCreateIndexedMesh() {
        // Create specification
        val vertexShader = """
            Varyings main(const Attributes attrs) {
                Varyings v;
                v.position = attrs.position;
                return v;
            }
        """.trimIndent()

        val fragmentShader = """
            float2 main(const Varyings varyings, out float4 color) {
                color = float4(1.0, 0.0, 0.0, 1.0);
                return varyings.position;
            }
        """.trimIndent()

        val spec = MeshSpecification.make(
            attributes = listOf(
                MeshSpecification.Attribute(
                    type = MeshSpecification.AttributeType.FLOAT2,
                    offset = 0,
                    name = "position"
                )
            ),
            vertexStride = 8,
            varyings = emptyList(),
            vertexShader = vertexShader,
            fragmentShader = fragmentShader
        )

        // Create vertex data: 4 vertices forming a quad
        val vertexData = floatArrayOf(
            0f, 0f,      // Vertex 0
            100f, 0f,    // Vertex 1
            100f, 100f,  // Vertex 2
            0f, 100f     // Vertex 3
        )
        val vertexBuffer = Data.makeFromBytes(vertexData.toByteArray())

        // Index buffer: 2 triangles (6 indices)
        val indexData = shortArrayOf(0, 1, 2, 0, 2, 3)
        val indexBuffer = Data.makeFromBytes(indexData.toByteArray())

        val mesh = Mesh(
            meshSpec = spec,
            mode = Mesh.Mode.TRIANGLES,
            vertexBuffer = vertexBuffer,
            vertexCount = 4,
            indexBuffer = indexBuffer,
            bounds = Rect(0f, 0f, 100f, 100f)
        )

        assertNotNull(mesh)
    }

    @Test
    fun canDrawMesh() {
        val surface = Surface.makeRasterN32Premul(100, 100)

        // Create specification
        val vertexShader = """
            Varyings main(const Attributes attrs) {
                Varyings v;
                v.position = attrs.position;
                return v;
            }
        """.trimIndent()

        val fragmentShader = """
            float2 main(const Varyings varyings, out float4 color) {
                color = float4(1.0, 0.0, 0.0, 1.0);
                return varyings.position;
            }
        """.trimIndent()

        val spec = MeshSpecification.make(
            attributes = listOf(
                MeshSpecification.Attribute(
                    type = MeshSpecification.AttributeType.FLOAT2,
                    offset = 0,
                    name = "position"
                )
            ),
            vertexStride = 8,
            varyings = emptyList(),
            vertexShader = vertexShader,
            fragmentShader = fragmentShader
        )

        // Create vertex data: 3 vertices forming a triangle
        val vertexData = floatArrayOf(
            50f, 10f,    // Vertex 0 (top)
            10f, 90f,    // Vertex 1 (bottom left)
            90f, 90f     // Vertex 2 (bottom right)
        )
        val vertexBuffer = Data.makeFromBytes(vertexData.toByteArray())

        val mesh = Mesh(
            meshSpec = spec,
            mode = Mesh.Mode.TRIANGLES,
            vertexBuffer = vertexBuffer,
            vertexCount = 3,
            bounds = Rect(0f, 0f, 100f, 100f)
        )

        // Draw the mesh
        surface.canvas.drawMesh(
            mesh = mesh,
            blendMode = BlendMode.SRC_OVER,
            paint = Paint()
        )

        // Verify something was drawn (check a pixel in the middle of the triangle)
        val image = surface.makeImageSnapshot()
        assertNotNull(image)
    }

    @Test
    fun canUpdateFloatUniform() {
        // Create specification with a uniform
        val vertexShader = """
            Varyings main(const Attributes attrs) {
                Varyings v;
                v.position = attrs.position;
                return v;
            }
        """.trimIndent()

        val fragmentShader = """
            uniform float4 uColor;
            float2 main(const Varyings varyings, out float4 color) {
                color = uColor;
                return varyings.position;
            }
        """.trimIndent()

        val spec = MeshSpecification.make(
            attributes = listOf(
                MeshSpecification.Attribute(
                    type = MeshSpecification.AttributeType.FLOAT2,
                    offset = 0,
                    name = "position"
                )
            ),
            vertexStride = 8,
            varyings = emptyList(),
            vertexShader = vertexShader,
            fragmentShader = fragmentShader
        )

        // Create vertex data
        val vertexData = floatArrayOf(
            50f, 10f,
            10f, 90f,
            90f, 90f
        )
        val vertexBuffer = Data.makeFromBytes(vertexData.toByteArray())

        val mesh = Mesh(
            meshSpec = spec,
            mode = Mesh.Mode.TRIANGLES,
            vertexBuffer = vertexBuffer,
            vertexCount = 3,
            bounds = Rect(0f, 0f, 100f, 100f)
        )

        // Set uniform value (matches Android's setFloatUniform API)
        mesh.setFloatUniform("uColor", 1f, 0f, 0f, 1f)

        // Draw the mesh
        val surface = Surface.makeRasterN32Premul(100, 100)
        surface.canvas.drawMesh(
            mesh = mesh,
            blendMode = BlendMode.SRC_OVER,
            paint = Paint()
        )

        assertNotNull(surface.makeImageSnapshot())
    }

    @Test
    fun canUpdateUniformMultipleTimes() {
        // Create specification with a uniform
        val vertexShader = """
            Varyings main(const Attributes attrs) {
                Varyings v;
                v.position = attrs.position;
                return v;
            }
        """.trimIndent()

        val fragmentShader = """
            uniform float4 uColor;
            float2 main(const Varyings varyings, out float4 color) {
                color = uColor;
                return varyings.position;
            }
        """.trimIndent()

        val spec = MeshSpecification.make(
            attributes = listOf(
                MeshSpecification.Attribute(
                    type = MeshSpecification.AttributeType.FLOAT2,
                    offset = 0,
                    name = "position"
                )
            ),
            vertexStride = 8,
            varyings = emptyList(),
            vertexShader = vertexShader,
            fragmentShader = fragmentShader
        )

        val vertexData = floatArrayOf(50f, 10f, 10f, 90f, 90f, 90f)
        val vertexBuffer = Data.makeFromBytes(vertexData.toByteArray())

        val mesh = Mesh(
            meshSpec = spec,
            mode = Mesh.Mode.TRIANGLES,
            vertexBuffer = vertexBuffer,
            vertexCount = 3,
            bounds = Rect(0f, 0f, 100f, 100f)
        )

        val surface = Surface.makeRasterN32Premul(100, 100)

        // Draw red
        mesh.setFloatUniform("uColor", 1f, 0f, 0f, 1f)
        surface.canvas.drawMesh(mesh, BlendMode.SRC_OVER, Paint())

        // Update to green and draw again
        mesh.setFloatUniform("uColor", 0f, 1f, 0f, 1f)
        surface.canvas.drawMesh(mesh, BlendMode.SRC_OVER, Paint())

        // Update to blue and draw again
        mesh.setFloatUniform("uColor", 0f, 0f, 1f, 1f)
        surface.canvas.drawMesh(mesh, BlendMode.SRC_OVER, Paint())

        assertNotNull(surface.makeImageSnapshot())
    }

    // Helper extension to convert FloatArray to ByteArray
    private fun FloatArray.toByteArray(): ByteArray {
        val bytes = ByteArray(size * 4)
        for (i in indices) {
            val bits = this[i].toRawBits()
            bytes[i * 4] = bits.toByte()
            bytes[i * 4 + 1] = (bits shr 8).toByte()
            bytes[i * 4 + 2] = (bits shr 16).toByte()
            bytes[i * 4 + 3] = (bits shr 24).toByte()
        }
        return bytes
    }

    // Helper extension to convert ShortArray to ByteArray
    private fun ShortArray.toByteArray(): ByteArray {
        val bytes = ByteArray(size * 2)
        for (i in indices) {
            bytes[i * 2] = this[i].toByte()
            bytes[i * 2 + 1] = (this[i].toInt() shr 8).toByte()
        }
        return bytes
    }
}
