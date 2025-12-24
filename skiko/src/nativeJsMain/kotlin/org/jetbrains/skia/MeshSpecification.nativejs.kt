package org.jetbrains.skia

import org.jetbrains.skia.impl.Native
import org.jetbrains.skia.impl.NativePointer
import org.jetbrains.skia.impl.withStringReferenceResult

/**
 * Native/JS implementation: Result struct must be checked for errors.
 */
internal actual fun MeshSpecification.Companion.makeFromResultPtr(ptr: NativePointer): MeshSpecification {
    val errorPtr = MeshSpecification_Result_nGetError(ptr)
    if (errorPtr == Native.NullPointer) {
        val specPtr = MeshSpecification_Result_nGetPtr(ptr)
        MeshSpecification_Result_nDestroy(ptr)
        return MeshSpecification(specPtr)
    } else {
        // Error string is owned by Result
        val error = withStringReferenceResult { errorPtr }
        MeshSpecification_Result_nDestroy(ptr)
        throw RuntimeException(error)
    }
}
