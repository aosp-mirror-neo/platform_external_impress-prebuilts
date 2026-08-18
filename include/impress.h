/*
 * Copyright 2026 Google LLC
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 */

#ifndef THIRD_PARTY_IMPRESS_INTEROP_IMPRESS_H_
#define THIRD_PARTY_IMPRESS_INTEROP_IMPRESS_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

//------------------------------------------------------------------------------
// Math types mirroring C++ structures
//------------------------------------------------------------------------------

// Represents a 2D float vector.
typedef struct {
  float x;
  float y;
} ImpressFloat2;

// Represents a 3D float vector (position, scale, direction).
typedef struct {
  float x;
  float y;
  float z;
} ImpressFloat3;

// Represents a 4D float vector (color, etc).
typedef struct {
  float x;
  float y;
  float z;
  float w;
} ImpressFloat4;

// Represents a 3D rotation unit quaternion (x, y, z, w).
typedef struct {
  float x;
  float y;
  float z;
  float w;
} ImpressQuatF;

//------------------------------------------------------------------------------
// C API Lifetime and Naming Taxonomy
//------------------------------------------------------------------------------
// Types in this API fall into three categories of ownership and lifetime:
//
// 1. Value Handles (*Handle suffix):
//    - Lightweight structs passed by value (e.g., ImpressNodeHandle).
//    - Behave like weak pointers to C++ engine objects.
//    - No allocation/deallocation overhead. No lifecycle calls needed.
//
// 2. Ref-Counted Resource References (*Ref suffix):
//    - Opaque pointers managing shared engine resources or transient shared
//    handles.
//    - Wrapped C++ objects are kept alive as long as ref count > 0.
//    - Must call *Retain() to increment and *Release() to decrement.
//
// 3. Unique Opaque Pointers (Bare Names):
//    - Opaque pointers representing uniquely owned contexts or helpers.
//    - Created once and must be destroyed exactly once using *Destroy().
//    - Passing these pointers does NOT transfer ownership unless specified.
//------------------------------------------------------------------------------

#define IMPRESS_DEFINE_OPAQUE_PTR(object) typedef struct _##object* object

// A uniquely owned context managing a view container, rendering thread,
// swapchains, input dispatch, and the root scene graph.
IMPRESS_DEFINE_OPAQUE_PTR(ImpressView);

// A value handle managing a Node in the scene graph hierarchy, containing local
// transform data, parent/child links, and composed components.
//
// Create an invalid ImpressNodeHandle with ImpressNodeHandle node = {0};
typedef struct {
  uint64_t opaque[2];
} ImpressNodeHandle;

// A value handle managing a generic Component attached to a Node to define
// behavior.
//
// Create an invalid ImpressComponentHandle with ImpressComponentHandle
// component = {0};
typedef struct {
  uint64_t opaque[4];
} ImpressComponentHandle;

// A ref-counted reference representing an asynchronous operation.
IMPRESS_DEFINE_OPAQUE_PTR(ImpressFutureRef);

// A uniquely owned handle managing raw CPU-side geometry data (vertex and index
// buffers).
IMPRESS_DEFINE_OPAQUE_PTR(ImpressMeshData);

// A ref-counted reference managing a GPU-backed mesh ready for rendering.
IMPRESS_DEFINE_OPAQUE_PTR(ImpressMeshRef);

// A ref-counted reference managing an Image-Based Lighting asset.
IMPRESS_DEFINE_OPAQUE_PTR(ImpressIblAssetRef);

// A ref-counted reference managing an off-screen render destination.
IMPRESS_DEFINE_OPAQUE_PTR(ImpressRenderTargetRef);

// A ref-counted reference managing an Impress Material.
IMPRESS_DEFINE_OPAQUE_PTR(ImpressMaterialRef);

// A ref-counted reference managing an Impress Texture.
IMPRESS_DEFINE_OPAQUE_PTR(ImpressTextureRef);

// A uniquely owned handle managing a GPU synchronization fence.
IMPRESS_DEFINE_OPAQUE_PTR(ImpressRenderFence);

#undef IMPRESS_DEFINE_OPAQUE_PTR

// Touch/pointer interaction state tags.
typedef enum {
  IMPRESS_POINTER_STAGE_DOWN = 0,
  IMPRESS_POINTER_STAGE_MOVE = 1,
  IMPRESS_POINTER_STAGE_UP = 2,
} ImpressPointerStage;

// Keyboard key actions.
typedef enum {
  IMPRESS_KEY_ACTION_DOWN = 0,
  IMPRESS_KEY_ACTION_UP = 1,
} ImpressKeyAction;

typedef enum {
  FILAMENT_BACKEND_TYPE_NOOP = 0,
  FILAMENT_BACKEND_TYPE_OPENGL = 1,
} FilamentBackendType;

//------------------------------------------------------------------------------
// Texture Sampler Options
//------------------------------------------------------------------------------

typedef enum {
  IMPRESS_MIN_FILTER_NEAREST = 0,
  IMPRESS_MIN_FILTER_LINEAR = 1,
  IMPRESS_MIN_FILTER_NEAREST_MIPMAP_NEAREST = 2,
  IMPRESS_MIN_FILTER_LINEAR_MIPMAP_NEAREST = 3,
  IMPRESS_MIN_FILTER_NEAREST_MIPMAP_LINEAR = 4,
  IMPRESS_MIN_FILTER_LINEAR_MIPMAP_LINEAR = 5,
} ImpressMinFilter;

typedef enum {
  IMPRESS_MAG_FILTER_NEAREST = 0,
  IMPRESS_MAG_FILTER_LINEAR = 1,
} ImpressMagFilter;

typedef enum {
  IMPRESS_WRAP_MODE_CLAMP_TO_EDGE = 0,
  IMPRESS_WRAP_MODE_REPEAT = 1,
  IMPRESS_WRAP_MODE_MIRRORED_REPEAT = 2,
} ImpressWrapMode;

// Matches filament::TextureSampler and imp::TextureSamplerOptions parameters.
typedef struct {
  ImpressWrapMode wrap_mode;
  ImpressMagFilter mag_filter;
  ImpressMinFilter min_filter;
  float anisotropy;
} ImpressTextureSamplerOptions;

//------------------------------------------------------------------------------
// Error Status
//------------------------------------------------------------------------------

// Error status code return tags (mirrors absl::StatusCode).
typedef enum {
  IMPRESS_STATUS_OK = 0,
  IMPRESS_STATUS_CANCELLED = 1,
  IMPRESS_STATUS_UNKNOWN = 2,
  IMPRESS_STATUS_INVALID_ARGUMENT = 3,
  IMPRESS_STATUS_DEADLINE_EXCEEDED = 4,
  IMPRESS_STATUS_NOT_FOUND = 5,
  IMPRESS_STATUS_ALREADY_EXISTS = 6,
  IMPRESS_STATUS_FAILED_PRECONDITION = 9,
} ImpressStatusCode;

// Error status structure returned by fallible operations.
//
// Includes a status code and a C-style string detailing the error.
// Intended to mirror C++ absl::Status.
typedef struct {
  // The error code indicating success or type of failure.
  ImpressStatusCode code;

  // Detailed error message if the call failed.
  //
  // IMPORTANT: The message string is stored in a thread-local ring buffer.
  // It is only guaranteed to remain accurate until the next 16 fallible Impress
  // calls on the same thread, after which it may be overwritten.
  //
  // Callers must copy this string if they need to retain it. It is always safe
  // to access the pointer though, even if it has been overwritten.
  //
  // Will be NULL if code is IMPRESS_STATUS_OK.
  const char* message;
} ImpressStatus;

ImpressStatus ImpressStatusCreateOk();

// Creates an error ImpressStatus structure.
//
// If message is not NULL, it is copied into the thread-local ring buffer
// (following the 16-call lifetime rules described above).
//
// Returns the populated ImpressStatus struct.
ImpressStatus ImpressStatusCreateWithError(ImpressStatusCode error_code,
                                           const char* error_message);

//------------------------------------------------------------------------------
// View Lifecycle
//------------------------------------------------------------------------------

// Creates a standalone Impress view.
//
// Ownership starts with the caller. The caller is responsible for deallocating
// the returned handle by calling ImpressViewDestroy().
//
// `title` is the user-visible title of the view. Can be NULL, in which case it
// defaults to "Impress Interop". Returns a new ImpressView handle, or NULL if
// creation failed.
ImpressView ImpressViewCreate(const char* title);

// Creates and sets up a standalone hosted Impress view.
//
// Useful when rendering off-screen or headlessly.
//
// `title` is the user-visible title of the view. Can be NULL.
// `shared_egl_context` is an optional pointer to an EGLContext to share GPU
// resources with. `width` is the initial width of the offscreen swapchain.
// `height` is the initial height of the offscreen swapchain.
// `backend_type` is the Filament backend to use. NOOP is typically used for
// testing.
//
// Returns a new ImpressView handle, or NULL if initialization failed.
ImpressView ImpressViewCreateHosted(const char* title, void* shared_egl_context,
                                    uint32_t width, uint32_t height,
                                    FilamentBackendType backend_type);

// Creates and sets up a hosted view tied to a native window surface.
//
// Allocates internal Filament swapchains targeting the provided native window
// pointer.
//
// `title` is the user-visible title of the view. Can be NULL.
// `shared_egl_context` is an optional pointer to an EGLContext to share GPU
// resources with. `native_window_ptr` is the OS-specific native window handle
// (e.g., ANativeWindow* on Android). Must not be NULL. Returns a new
// ImpressView handle, or NULL if surface creation failed.
ImpressView ImpressViewCreateHostedOnWindow(const char* title,
                                            void* shared_egl_context,
                                            void* native_window_ptr);

// Callback function pointers for per-frame EGLImage acquisition and release.
//
// THREADING WARNING:
// No guarantees are made regarding which threads `acquire_egl_image` and
// `release_egl_image` callbacks are called on. Callback implementations MUST
// be thread-safe, non-blocking, and MUST NOT make assumptions about thread
// affinity or thread-local storage.
typedef struct {
  // Invoked before rendering a frame to obtain the active EGLImage and
  // dimensions. Must return an EGLImageKHR (void*) handle.
  void* (*acquire_egl_image)(void* user_data, uint32_t* out_width,
                             uint32_t* out_height);

  // Invoked after GPU frame rendering completion to release/recycle the image.
  //
  // NOTE: Since this callback doesn't get invoked until the GPU work completes,
  // it is possible for acquire_egl_image to be called multiple times before
  // this callback is invoked. However, it is **guaranteed** that this callback
  // will be invoked in the order of images acquired.
  void (*release_egl_image)(void* user_data, void* egl_image);

  // Opaque user data passed to callbacks.
  void* user_data;
} ImpressEglImageProvider;

// Creates an ImpressView configured to use the custom InteropEglPlatform.
//
// `title` is the user-visible title of the view. Can be NULL.
// `egl_display` is an optional pointer to an EGLDisplay (or
// NULL/EGL_NO_DISPLAY) to force Filament to use a specific EGLDisplay instance.
// `shared_egl_context` is an optional pointer to an EGLContext to share GPU
// resources with.
// `provider` is a pointer to an ImpressEglImageProvider providing per-frame
// EGLImage handles. Must not be NULL.
// Returns a new ImpressView handle, or NULL if initialization failed.
ImpressView ImpressViewCreateHostedWithEglPlatform(
    const char* title, void* egl_display, void* shared_egl_context,
    ImpressEglImageProvider* provider);

// Wraps an existing, externally managed C++ View instance into a C API handle.
//
// No lifecycle ownership is claimed; calling ImpressViewDestroy() will free the
// wrapper block but will NOT delete the native View pointer.
//
// `cpp_view_ptr` is the pointer to the existing imp::View instance. Must not be
// NULL. Note that some functions (like ImpressNodeGetComponent) perform a
// static_cast on this pointer to imp_aaos_interop::InteropView. Therefore,
// `cpp_view_ptr` must point to an imp::View that was explicitly instantiated
// as an InteropView (e.g., imp::View::Create<imp_aaos_interop::InteropView>()),
// otherwise it will invoke undefined behavior.
//
// Returns a new ImpressView handle, or NULL if wrapper creation failed.
ImpressView ImpressViewCreateFromExisting(void* cpp_view_ptr);

// Destroys the view container context, releasing Filament Engine resources and
// owned contexts if owned by this handle.
//
// `view` is the view handle to destroy. Safe to call with NULL.
void ImpressViewDestroy(ImpressView view);

// Triggers initial Setup of Impress. Called automatically when using the
// "Hosted" create functions.
void ImpressViewSetup(ImpressView view);

// Renders the next frame of the view under the current vsync interval clocks.
//
// Updates animations, physics simulation, component ticks, and issues draw
// calls to the pipeline.
//
// `view` is the view handle to render. Must not be NULL.
// `previous_vsync_nanos` is the timestamp of the previous vsync mark in
// nanoseconds. `next_vsync_nanos` is the expected timestamp of the next vsync
// mark in nanoseconds.
void ImpressViewRenderNextFrame(ImpressView view, uint64_t previous_vsync_nanos,
                                uint64_t next_vsync_nanos);

// Sets the window viewport bounds size.
//
// `view` is the view handle to resize. Must not be NULL.
// `width` is the target width in pixels.
// `height` is the target height in pixels.
void ImpressViewResize(ImpressView view, uint32_t width, uint32_t height);

// Dispatches standard cursor/touch inputs to the view's InputManager.
//
// Coordinates map directly to the viewport coordinates space.
//
// `view` is the view handle. Must not be NULL.
// `stage` is the touch action stage (DOWN, MOVE, UP).
// `x` is the horizontal coordinate of the pointer.
// `y` is the vertical coordinate of the pointer.
void ImpressViewSendPointerEvent(ImpressView view, ImpressPointerStage stage,
                                 float x, float y);

// Dispatches key configurations to the view's InputManager.
//
// `view` is the view handle. Must not be NULL.
// `action` is the keyboard action (UP, DOWN).
// `key_code` is the virtual key code of the key.
void ImpressViewSendKeyEvent(ImpressView view, ImpressKeyAction action,
                             int32_t key_code);

//------------------------------------------------------------------------------
// External Compositing & Synchronization
//------------------------------------------------------------------------------

// Creates a RenderTarget wrapper around an external native OpenGL Texture ID.
//
// Essential for direct external compositing (e.g., rendering directly into an
// external texture allocated by system window managers or graphics buffers).
//
// `view` is the view handle. Must not be NULL.
// `native_texture_id` is the raw GL texture ID.
// `width` is the width of the texture destination in pixels.
// `height` is the height of the texture destination in pixels.
// Returns a new ImpressRenderTargetRef reference, or NULL on failure.
ImpressRenderTargetRef ImpressRenderTargetCreateFromExternalTexture(
    ImpressView view, uint32_t native_texture_id, uint32_t width,
    uint32_t height);

// Binds a specific RenderTargetRef as the primary visual output of the view.
// Pass `nullptr` to revert back to the default headless swap chain.
void ImpressViewSetRenderTarget(ImpressView view,
                                ImpressRenderTargetRef target);

// Increments/Decrements the reference count.
// At 0, automatically destroys the underlying Filament Texture and
// RenderTarget.
void ImpressRenderTargetRetain(ImpressRenderTargetRef target);
void ImpressRenderTargetRelease(ImpressRenderTargetRef target);

// Injects a sync fence into the GPU command stream and returns a handle.
ImpressRenderFence ImpressViewCreateRenderFence(ImpressView view);

// Blocks the calling thread until the GPU has passed the injected fence.
// Returns true if the condition was satisfied, false on timeout or error.
bool ImpressViewWaitRenderFence(ImpressView view, ImpressRenderFence fence,
                                uint64_t timeout_nanos);

// Deletes the render fence handle, destroying the wrapper and releasing
// resources.
void ImpressRenderFenceDestroy(ImpressRenderFence fence);

//------------------------------------------------------------------------------
// Scene Graph Hierarchy and Node Management
//------------------------------------------------------------------------------

// Creates an Impress Node.
ImpressNodeHandle ImpressViewCreateNode(ImpressView view);

// Destroys the Impress Node passed in.
void ImpressViewDestroyNode(ImpressView view, ImpressNodeHandle node);

// Checks if the node is valid.
bool ImpressNodeIsValid(ImpressNodeHandle node);

// Configures the node's parent directory in the graph.
void ImpressNodeSetParent(ImpressNodeHandle node, ImpressNodeHandle parent);

// Returns the parent node wrapper. Returns null if node is root.
ImpressNodeHandle ImpressNodeGetParent(ImpressNodeHandle node);

// Returns the number of direct children of the node.
size_t ImpressNodeGetChildrenCount(ImpressNodeHandle node);

// Fills the provided array with the nodes direct children.
//
// If children_capacity is less than the actual number of children, only the
// first children_capacity elements are filled.
void ImpressNodeGetChildren(ImpressNodeHandle node,
                            ImpressNodeHandle* out_children,
                            size_t children_capacity);

// Searches children recursively for a matching name.
ImpressNodeHandle ImpressNodeFindByName(ImpressNodeHandle node,
                                        const char* name);

// Sets the enabled state of the node.
void ImpressNodeSetEnabled(ImpressNodeHandle node, bool enabled);

// Checks if the node is enabled.
bool ImpressNodeIsEnabled(ImpressNodeHandle node);

// Check if the node is active.
//
// A node is active if it is enabled and all of its ancestors are enabled.
bool ImpressNodeIsActive(ImpressNodeHandle node);

// Sets position vector relative to parent coordinates.
void ImpressNodeSetLocalPosition(ImpressNodeHandle node,
                                 ImpressFloat3 position);

// Gets position vector relative to parent coordinates.
ImpressFloat3 ImpressNodeGetLocalPosition(ImpressNodeHandle node);

// Sets rotation quaternion relative to parent coordinates.
void ImpressNodeSetLocalRotation(ImpressNodeHandle node, ImpressQuatF rotation);

// Gets rotation quaternion relative to parent coordinates.
ImpressQuatF ImpressNodeGetLocalRotation(ImpressNodeHandle node);

// Sets local scaling properties.
void ImpressNodeSetLocalScale(ImpressNodeHandle node, ImpressFloat3 scale);

// Gets local scaling properties.
ImpressFloat3 ImpressNodeGetLocalScale(ImpressNodeHandle node);

// Sets the local forward vector of the node, changing the local rotation.
void ImpressNodeSetLocalForward(ImpressNodeHandle node, ImpressFloat3 forward);

// Sets the node registration name identifier.
void ImpressNodeSetName(ImpressNodeHandle node, const char* name);

// Gets the node registration name identifier.
const char* ImpressNodeGetName(ImpressNodeHandle node);

//------------------------------------------------------------------------------
// General Component Management
//------------------------------------------------------------------------------

// Impress component types supported by the C API.
typedef enum {
  IMPRESS_COMPONENT_MESH_RENDERER = 0,
  IMPRESS_COMPONENT_GLTF_RENDERER = 1,
  IMPRESS_COMPONENT_GLTF_SCENE = 2,
  IMPRESS_COMPONENT_GLTF_ANIMATOR = 3,
  IMPRESS_COMPONENT_CAMERA = 4,
  IMPRESS_COMPONENT_LIGHT = 5,
  IMPRESS_COMPONENT_TEXT_RENDERER = 6,
  IMPRESS_COMPONENT_TYPE_COUNT = 7,
} ImpressComponentType;

// Gets the component of the given type from the given node if present.
ImpressComponentHandle ImpressNodeGetComponent(ImpressNodeHandle node,
                                               ImpressComponentType type);

// Check if the component is valid.
bool ImpressComponentIsValid(ImpressComponentHandle component);

// Toggles component rendering and tick cycles.
void ImpressComponentSetEnabled(ImpressComponentHandle component, bool enabled);

// Checks if the component is enabled.
bool ImpressComponentIsEnabled(ImpressComponentHandle component);

// Checks if the component is active.
//
// A component is active if it is enabled and the node it is attached to is
// active.
bool ImpressComponentIsActive(ImpressComponentHandle component);

// Detaches and destroys a component from the given node.
void ImpressNodeRemoveComponent(ImpressNodeHandle node,
                                ImpressComponentType type);

//------------------------------------------------------------------------------
// Futures
//------------------------------------------------------------------------------

// Types of resolved values that can be carried by ImpressFutureResult.
typedef enum {
  IMPRESS_FUTURE_VALUE_STATUS = 0,
  IMPRESS_FUTURE_VALUE_NODE = 1,
  IMPRESS_FUTURE_VALUE_COMPONENT = 2,
  IMPRESS_FUTURE_VALUE_MATERIAL = 3,
  IMPRESS_FUTURE_VALUE_TEXTURE = 4,
  IMPRESS_FUTURE_VALUE_IBL = 5,
  IMPRESS_FUTURE_VALUE_CUSTOM = 6,
} ImpressFutureValueType;

// Union of all possible future result values.
typedef union {
  ImpressNodeHandle node;
  ImpressComponentHandle component;
  // Must be retained by the C API user for the ImpressMaterialRef reference to
  // remain valid beyond the callback.
  //
  // Note: It is safe to forward this pointer directly into a returned
  // ImpressFutureResult in ImpressFutureThenResult without calling Retain.
  ImpressMaterialRef material;
  // Must be retained by the C API user for the ImpressTextureRef reference to
  // remain valid beyond the callback.
  //
  // Note: It is safe to forward this pointer directly into a returned
  // ImpressFutureResult in ImpressFutureThenResult without calling Retain.
  ImpressTextureRef texture;
  // Must be retained by the C API user for the ImpressIblAssetRef reference to
  // remain valid beyond the callback.
  //
  // Note: It is safe to forward this pointer directly into a returned
  // ImpressFutureResult in ImpressFutureThenResult without calling Retain.
  ImpressIblAssetRef ibl;
  // Pointer to a custom data structure defined by the C API user.
  void* custom;
} ImpressFutureValue;

// Unified result structure passed to all future callbacks.
typedef struct {
  // Completion status. If code is not OK, the value union is undefined.
  ImpressStatus status;
  // Tag indicating which union member is populated.
  ImpressFutureValueType type;
  // The resolved value union.
  ImpressFutureValue value;
} ImpressFutureResult;

// Callback signature for ThenVoid.
typedef void (*ImpressFutureVoidCallback)(void* user_data,
                                          const ImpressFutureResult* result);

// Callback signature for ThenResult.
typedef ImpressFutureResult (*ImpressFutureResultCallback)(
    void* user_data, const ImpressFutureResult* result);

// Callback signature for ThenFuture.
typedef ImpressFutureRef (*ImpressFutureChainCallback)(
    void* user_data, const ImpressFutureResult* result);

// Waits for the future to complete or for the returned future to be cancelled,
// then invokes the callback with the result.
//
// The returned future holds a status only.
ImpressFutureRef ImpressFutureThenVoid(ImpressFutureRef future,
                                       ImpressFutureVoidCallback callback,
                                       void* user_data);

// Waits for the future to complete or for the returned future to be cancelled,
// then invokes the callback with the result.
//
// The returned future holds the result of the callback.
//
// Note: To keep a reference counted resource valid beyond the callback, the
// callback must call the appropriate Retain() C API function. However, if the
// callback forwards the reference counted resource directly to the returned
// result, it is safe to do so without calling Retain. The implementation
// ensures identical forwarded pointers are not double-released.
ImpressFutureRef ImpressFutureThenResult(ImpressFutureRef future,
                                         ImpressFutureResultCallback callback,
                                         void* user_data);

// Waits for the future to complete or for the returned future to be cancelled,
// then invokes the callback with the result.
//
// The returned future holds the result of the future returned by the callback.
ImpressFutureRef ImpressFutureThenFuture(ImpressFutureRef future,
                                         ImpressFutureChainCallback callback,
                                         void* user_data);

// Creates a successful status future result.
ImpressFutureResult ImpressFutureResultCreateOk();

// Creates a pre-failed future result with the given status.
ImpressFutureResult ImpressFutureResultCreateFromErrorStatus(
    ImpressStatus status);

// Creates a future result carrying a Node value.
ImpressFutureResult ImpressFutureResultCreateWithNode(ImpressNodeHandle node);

// Creates a future result carrying a Component value.
ImpressFutureResult ImpressFutureResultCreateWithComponent(
    ImpressComponentHandle component);

// Creates a future result carrying a Material value.
ImpressFutureResult ImpressFutureResultCreateWithMaterial(
    ImpressMaterialRef material);

// Creates a future result carrying an IBL asset value.
ImpressFutureResult ImpressFutureResultCreateWithIbl(ImpressIblAssetRef ibl);

// Creates a future result carrying a Texture value.
ImpressFutureResult ImpressFutureResultCreateWithTexture(
    ImpressTextureRef texture);

// Creates a future result carrying a custom user data pointer.
ImpressFutureResult ImpressFutureResultCreateWithCustom(void* custom);

// Creates a completed future from a future result.
//
// The returned future will immediately resolve to the given result.
ImpressFutureRef ImpressFutureCreateFromFutureResult(
    ImpressFutureResult result);

// Creates a pre-failed future with the given status and message.
// The status.message will be copied internally to populate the future's error.
ImpressFutureRef ImpressFutureCreateFromErrorStatus(ImpressStatus status);

// Retains the future by the given handle, keeping it alive until the handle is
// destroyed.
void ImpressFutureKeptByNode(ImpressFutureRef future, ImpressNodeHandle node);
void ImpressFutureKeptByComponent(ImpressFutureRef future,
                                  ImpressComponentHandle component);
void ImpressFutureKeptByView(ImpressFutureRef future, ImpressView view);

// Increments future reference count.
void ImpressFutureRetain(ImpressFutureRef future);

// Decrements future reference count.
void ImpressFutureRelease(ImpressFutureRef future);

//------------------------------------------------------------------------------
// Material Management
//------------------------------------------------------------------------------

// Specifying lighting model for GltfMaterial.
typedef enum {
  IMPRESS_GLTF_MATERIAL_LIGHTING_MODEL_LIT = 0,
  IMPRESS_GLTF_MATERIAL_LIGHTING_MODEL_UNLIT = 1,
} ImpressGltfMaterialLightingModel;

// Specifying blend mode for GltfMaterial.
typedef enum {
  IMPRESS_GLTF_MATERIAL_BLEND_MODE_OPAQUE = 0,
  IMPRESS_GLTF_MATERIAL_BLEND_MODE_MASKED = 1,
  IMPRESS_GLTF_MATERIAL_BLEND_MODE_TRANSPARENT = 2,
  IMPRESS_GLTF_MATERIAL_BLEND_MODE_REFRACTIVE = 3,
} ImpressGltfMaterialBlendMode;

// Specifying double sided mode for GltfMaterial.
typedef enum {
  IMPRESS_GLTF_MATERIAL_DOUBLE_SIDED_MODE_SINGLE_SIDED = 0,
  IMPRESS_GLTF_MATERIAL_DOUBLE_SIDED_MODE_DOUBLE_SIDED = 1,
} ImpressGltfMaterialDoubleSidedMode;

// Specifying depth clear material mode for GltfMaterial.
typedef enum {
  IMPRESS_GLTF_MATERIAL_DEPTH_CLEAR_MATERIAL_DISABLED = 0,
  IMPRESS_GLTF_MATERIAL_DEPTH_CLEAR_MATERIAL_ENABLED = 1,
} ImpressGltfMaterialDepthClearMaterial;

// Defines the configuration spec for loading a GltfMaterial.
typedef struct {
  ImpressGltfMaterialLightingModel lighting_model;
  ImpressGltfMaterialBlendMode blend_mode;
  ImpressGltfMaterialDoubleSidedMode double_sided_mode;
  ImpressGltfMaterialDepthClearMaterial depth_clear_material;
} ImpressGltfMaterialSpec;

// Loads a GltfMaterial asynchronously based on the given spec.
//
// Returns a future that resolves to an ImpressMaterialRef representing the
// loaded GltfMaterial.
//
// GltfMaterial is a type of ImpressMaterialRef representing generic
// ubershaders that conform to the glTF 2.0 Specification.
//
// Usage:
//   The resolved ImpressMaterialRef can be applied to primitives via
//   ImpressComponentMeshRendererSetMaterial().
//
// Parameter Setting:
//   Parameters can be set dynamically using the ImpressMaterialTrySetParameter*
//   family of functions (e.g., ImpressMaterialTrySetParameterFloat4).
//
//   Common supported parameter names (as strings) include:
//     - "baseColorFactor" (float4, default [1,1,1,1])
//     - "metallicFactor" (float, default 1.0)
//     - "roughnessFactor" (float, default 1.0)
//     - "normalScale" (float, default 1.0)
//     - "aoStrength" (float, default 1.0)
//     - "emissiveFactor" (float3, default [0,0,0])
//     - "clearcoat_roughness_normal_factors" (float3)
//     - "sheenColorFactor" (float3, default [0,0,0])
//     - "sheenRoughnessFactor" (float, default 0.0)
//     - "transmissionFactor" (float, default 0.0)
//     - "thicknessFactor" (float, default 0.0)
//     - "attenuationDistance" (float, default max float)
//     - "attenuationColor" (float3, default [1,1,1])
//     - "indexOfRefraction" (float, default 1.5)
//
// Which parameters are available is determined by the GltfMaterialSpec.
//
// IMPORTANT (Vertex Attributes):
//   GltfMaterial requires specific vertex attributes to be present in the
//   mesh it is applied to. If any of these are missing, rendering may fail
//   or behave unexpectedly:
//     - POSITION (always required)
//     - COLOR (required even if not using vertex colors, to avoid
//     multiplication
//              with zero defaults; e.g. set to white [1,1,1,1])
//     - UV0 (primary texture coordinates)
//     - UV1 (secondary texture coordinates)
//     - TANGENTS (required ONLY if using a Lit lighting model)
//
//   Ensure custom meshes (like a simple Quad) generate these attributes with
//   appropriate defaults.
ImpressFutureRef ImpressViewLoadGltfMaterial(ImpressView view,
                                             ImpressGltfMaterialSpec spec);

// Loads a material asynchronously from the given asset path.
// The asset must be a .cmat file compiled through filament's matc tool.
//
// Returns a future that resolves to an ImpressMaterialRef representing the
// loaded CustomMaterial.
ImpressFutureRef ImpressViewLoadMaterial(ImpressView view,
                                         const char* asset_path);

// Increments the reference count of the material handle.
void ImpressMaterialRetain(ImpressMaterialRef material);

// Decrements the reference count of the material handle, freeing the wrapper
// when it reaches 0.
void ImpressMaterialRelease(ImpressMaterialRef material);

// Returns the name of the material.
//
// The returned string is owned by the material and is valid until the material
// is destroyed or renamed.
const char* ImpressMaterialGetName(ImpressMaterialRef material);

// Returns true if the material has the parameter with the given name.
bool ImpressMaterialHasParameter(ImpressMaterialRef material, const char* name);

// Sets a float parameter on the material if it exists.
void ImpressMaterialTrySetParameterFloat(ImpressMaterialRef material,
                                         const char* name, float value);

// Sets a float2 parameter on the material if it exists.
void ImpressMaterialTrySetParameterFloat2(ImpressMaterialRef material,
                                          const char* name,
                                          ImpressFloat2 value);

// Sets a float3 parameter on the material if it exists.
void ImpressMaterialTrySetParameterFloat3(ImpressMaterialRef material,
                                          const char* name,
                                          ImpressFloat3 value);

// Sets a float4 parameter on the material if it exists.
void ImpressMaterialTrySetParameterFloat4(ImpressMaterialRef material,
                                          const char* name,
                                          ImpressFloat4 value);

// Sets a texture parameter on the material if it exists.
//
// `sampler_options` is an optional struct to specify sampler parameters. If
// NULL, default sampler options are used.
void ImpressMaterialTrySetParameterTexture(
    ImpressMaterialRef material, const char* name, ImpressTextureRef value,
    const ImpressTextureSamplerOptions* sampler_options);

// Sets a bool parameter on the material if it exists.
void ImpressMaterialTrySetParameterBool(ImpressMaterialRef material,
                                        const char* name, bool value);

// Sets an int parameter on the material if it exists.
void ImpressMaterialTrySetParameterInt(ImpressMaterialRef material,
                                       const char* name, int32_t value);

//------------------------------------------------------------------------------
// Specific Component Management
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
// GltfScene Component Management
//------------------------------------------------------------------------------

// Retrieves a handle to a sub-node inside a glTF model hierarchy by its name.
ImpressNodeHandle ImpressComponentGltfSceneGetOrCreateNode(
    ImpressComponentHandle gltf_scene_component, const char* bone_name);

//------------------------------------------------------------------------------
// GltfAnimator Component Management
//------------------------------------------------------------------------------

// Attaches a GLTF animator component.
ImpressComponentHandle ImpressNodeAddComponentGltfAnimator(
    ImpressNodeHandle node);

// Starts playing the animation with the given name on the glTF.
void ImpressComponentGltfAnimatorPlay(ImpressComponentHandle animator_component,
                                      const char* animation_name, bool loop,
                                      float speed_multiplier);

// Stops the animation with the given name on the glTF.
void ImpressComponentGltfAnimatorStop(
    ImpressComponentHandle animator_component);

//------------------------------------------------------------------------------
// GltfRenderer Component Management
//------------------------------------------------------------------------------

// Returns the number of materials in the glTF renderer.
size_t ImpressComponentGltfRendererGetMaterialCount(
    ImpressComponentHandle gltf_renderer);

// Fills the provided array with the materials of the glTF renderer.
//
// If materials_capacity is less than the number of materials in the glTF
// renderer, only the first materials_capacity materials will be filled.
//
// Each returned material handle has a reference count of 1. The caller is
// responsible for releasing them.
void ImpressComponentGltfRendererGetMaterials(
    ImpressComponentHandle gltf_renderer, ImpressMaterialRef* out_materials,
    size_t materials_capacity);

//------------------------------------------------------------------------------
// MeshRenderer Component Management
//------------------------------------------------------------------------------

// Attaches a MeshRenderer component to the node with the given number of
// primitives.
ImpressComponentHandle ImpressNodeAddMeshRenderer(ImpressNodeHandle node,
                                                  uint32_t primitive_count);

// Sets the mesh for the given mesh renderer primitive.
//
// Noop if the mesh or mesh renderer is invalid.
void ImpressComponentMeshRendererSetMesh(ImpressComponentHandle mesh_renderer,
                                         ImpressMeshRef mesh,
                                         uint32_t primitive_index);

// Sets the material for the given mesh renderer primitive.
//
// Noop if the material or mesh renderer is invalid.
void ImpressComponentMeshRendererSetMaterial(
    ImpressComponentHandle mesh_renderer, ImpressMaterialRef material,
    uint32_t primitive_index);

//------------------------------------------------------------------------------
// Light Component Management
//------------------------------------------------------------------------------

// Supported light types.
typedef enum {
  IMPRESS_LIGHT_DIRECTIONAL = 0,
  IMPRESS_LIGHT_POINT = 1,
  IMPRESS_LIGHT_SPOT = 2,
} ImpressLightType;

// Attaches a standard light source component.
ImpressComponentHandle ImpressNodeAddComponentLight(ImpressNodeHandle node,
                                                    ImpressLightType type);

// Sets light components color properties.
void ImpressComponentLightSetColor(ImpressComponentHandle light_component,
                                   ImpressFloat3 color);

// Sets light intensity in lux unit metrics.
void ImpressComponentLightSetIntensity(ImpressComponentHandle light_component,
                                       float intensity);

//------------------------------------------------------------------------------
// Text Renderer Component Management
//------------------------------------------------------------------------------

// Attaches a 3D text renderer component.
ImpressFutureRef ImpressNodeAddComponentTextRenderer(ImpressNodeHandle node,
                                                     const char* utf8_text,
                                                     float size_meters,
                                                     ImpressFloat3 color);

//------------------------------------------------------------------------------
// Camera Component Management
//------------------------------------------------------------------------------

// Sets the perspective parameters of the camera.
void ImpressComponentCameraSetProjection(
    ImpressComponentHandle camera_component, float fov_degrees,
    float aspect_ratio, float near_clip, float far_clip);

//------------------------------------------------------------------------------
// Mesh Management
//------------------------------------------------------------------------------

// Flags specifying the layout attributes present in vertex formats.
typedef enum {
  // Expected to be 3 floats.
  IMPRESS_VERTEX_ATTRIBUTE_POSITION = 1 << 0,
  // Expected to be 4 floats representing a tangent space quaternion.
  // Use NormalToTangent() helper to map normals to tangent space.
  IMPRESS_VERTEX_ATTRIBUTE_TANGENTS = 1 << 1,
  // Expected to be 4 floats representing vertex colors (RGBA).
  IMPRESS_VERTEX_ATTRIBUTE_COLOR = 1 << 2,
  // Expected to be 2 floats representing texture coordinates (u, v).
  IMPRESS_VERTEX_ATTRIBUTE_UV0 = 1 << 3,
  // Expected to be 2 floats representing texture coordinates (u, v).
  IMPRESS_VERTEX_ATTRIBUTE_UV1 = 1 << 4,
} ImpressVertexAttributeFlags;

// Allocates CPU-side vertex/index mesh data containers.
ImpressMeshData ImpressMeshDataCreate(ImpressView view, int32_t max_vertices,
                                      int32_t max_indices,
                                      uint32_t layout_attribute_flags);

// Updates CPU-side vertex buffers.
ImpressStatus ImpressMeshDataUpdateVertices(ImpressMeshData mesh_data,
                                            int32_t buffer_index,
                                            int32_t offset_in_bytes,
                                            const void* data,
                                            int32_t size_in_bytes);

// Updates CPU-side index buffers.
ImpressStatus ImpressMeshDataUpdateIndices(ImpressMeshData mesh_data,
                                           int32_t offset_in_bytes,
                                           const void* data,
                                           int32_t size_in_bytes);

// Releases CPU-side mesh data buffers, destroying the wrapper.
void ImpressMeshDataDestroy(ImpressMeshData mesh_data);

// Creates a GPU-backed Mesh resource initialized with the contents of the given
// CPU MeshData.
ImpressMeshRef ImpressMeshCreate(ImpressView view, ImpressMeshData mesh_data);

// Uploads/Updates the GPU mesh buffers with the current contents of the given
// CPU MeshData.
void ImpressMeshUpdateMeshData(ImpressMeshRef mesh, ImpressMeshData mesh_data);

// Increments mesh reference count.
void ImpressMeshRetain(ImpressMeshRef mesh);

// Decrements mesh reference count.
void ImpressMeshRelease(ImpressMeshRef mesh);

//------------------------------------------------------------------------------
// Texture Management
//------------------------------------------------------------------------------

// Loads a texture asynchronously. Returns loader Future task handle.
//
// `sampler_options` is an optional struct to specify sampler parameters. If
// NULL, default sampler options are used.
ImpressFutureRef ImpressViewLoadTexture(
    ImpressView view, const char* asset_path,
    const ImpressTextureSamplerOptions* sampler_options);

// Retains a reference to an Impress texture.
// Returns the reference after incrementing its reference count.
ImpressTextureRef ImpressTextureRetain(ImpressTextureRef texture);

// Releases a reference to an Impress texture.
void ImpressTextureRelease(ImpressTextureRef texture);

//------------------------------------------------------------------------------
// Image-Based Lighting Management
//------------------------------------------------------------------------------

// Loads a pre-baked environment reflections and irradiance asset file.
ImpressFutureRef ImpressViewLoadImageBasedLighting(ImpressView view,
                                                   const char* asset_path);

// Increments IBL reference count.
void ImpressIblAssetRetain(ImpressIblAssetRef ibl_asset);

// Decrements IBL reference count.
void ImpressIblAssetRelease(ImpressIblAssetRef ibl_asset);

//------------------------------------------------------------------------------
// Model Loading
//------------------------------------------------------------------------------

// Loads a glTF scene asynchronously. Returns loader Future task handle.
ImpressFutureRef ImpressViewLoadModel(ImpressView view, const char* asset_path);

//------------------------------------------------------------------------------
// View Management
//------------------------------------------------------------------------------

// Retrieves the active camera node of the view.
ImpressNodeHandle ImpressViewGetCameraNode(ImpressView view);

// Binds an environment image-based light asset maps container to the view
// scene.
void ImpressViewSetImageBasedLighting(ImpressView view,
                                      ImpressIblAssetRef ibl_asset);

//------------------------------------------------------------------------------
// Math
//------------------------------------------------------------------------------

// Converts a normal vector component to a tangent quaternion.
//
// Useful when creating dynamic meshes that require tangents for realistic
// lighting calculations.
ImpressQuatF NormalToTangent(ImpressFloat3 normal);

#ifdef __cplusplus
}
#endif

#endif  // THIRD_PARTY_IMPRESS_INTEROP_IMPRESS_H_
