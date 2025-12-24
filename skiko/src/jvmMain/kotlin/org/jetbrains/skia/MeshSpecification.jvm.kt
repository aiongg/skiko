package org.jetbrains.skia

import org.jetbrains.skia.impl.NativePointer

/**
 * JVM implementation: errors are thrown as exceptions in the C++ layer,
 * so if we get a valid pointer, it's a success.
 */
internal actual fun MeshSpecification.Companion.makeFromResultPtr(ptr: NativePointer): MeshSpecification {
    if (ptr == 0L) {
        throw RuntimeException("Failed to create MeshSpecification")
    }
    return MeshSpecification(ptr)
}
