#pragma once

#include "kotek_sdk_ui_element.h"
#include <kotek.core.enum/include/kotek_core_enum.h>
#include <kotek.core.types.numerics/include/kotek_core_types_numerics.h>
#include <kotek.core.containers.shared_ptr/include/kotek_core_containers_shared_ptr.h>
#include <kotek.core.containers.any/include/kotek_core_containers_any.h>
#include <kotek.core.containers.string/include/kotek_core_containers_string.h>
#include <kotek.core.containers.filesystem/include/kotek_core_containers_filesystem.h>
#include <kotek.core.containers.filesystem.path/include/kotek_core_containers_filesystem_path.h>
#include <kotek.core.containers.vector/include/kotek_core_containers_vector.h>
#include <kotek.core.defines_dependent.text/include/kotek_core_defines_dependent_text.h>
#include <kotek.core.containers.io/include/kotek_core_containers_io.h>
#include <kotek.core.ecs/include/kotek_core_ecs.h>

#include <utility>

// TODO: add ifdef for
// appropriate things if gl3 we
// need to check if gl3 is
// enabled if glfw we need to
// check if glfw is enabled and
// etc
#include <kotek.ui.imgui/include/imgui.h>
#include <kotek.ui.imgui/include/imgui_impl_glfw.h>
#include <kotek.ui.imgui/include/imgui_impl_opengl3.h>

#include "kotek_api_sdk.h"
#include "kotek_api_no_std.h"

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

class ktkMainManager;
class ktkIRenderDevice;
class ktkIRenderSwapchain;
class ktkIRenderFramePass;
class ktkIRenderFramePassContext;
class ktkIRenderGeometryManager;
class ktkIRenderGraph;
class ktkIRenderImgui;
class ktkIRenderResourceManager;
class ktkIRenderer;
class ktkProfiler;
class ktkConsole;
class ktkIConsole;
class ktkIFrameworkConfig;
KOTEK_END_NAMESPACE_CORE

// TODO: replace namespace to
// preprocessor
KOTEK_BEGIN_NAMESPACE_ENGINE
	class ktkWindow;
}

KOTEK_BEGIN_NAMESPACE_KTK

KOTEK_BEGIN_NAMESPACE_MATH
class vector2f;
class vector3f;
class vector4f;
class matrix2x2f;
class matrix3x3f;
class matrix4x4f;
class quaternionf;
KOTEK_END_NAMESPACE_MATH

KOTEK_END_NAMESPACE_KTK

KOTEK_BEGIN_NAMESPACE_RENDER
class ktkRenderStats;
KOTEK_END_NAMESPACE_RENDER

KOTEK_END_NAMESPACE_KOTEK

// without namespaces
// definitions
struct GLFWwindow;
struct ImGuiPlatformIO;
struct ImGuiViewport;
struct ImVec2;
struct ImVec4;

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_CORE

class ktkIRenderDevice
{
public:
	virtual ~ktkIRenderDevice(void) {}

	virtual void Initialize(KUN_CORE ktkMainManager* main_manager
	) = 0;
	virtual void Shutdown(void) = 0;
	virtual void Resize(
		ktkIRenderSwapchain* p_raw_swapchain,
		ktkIRenderer* p_raw_renderer,
		ktkIRenderResourceManager* p_raw_resource_manager,
		int width,
		int height
	) = 0;

	virtual int GetWidth(void) const noexcept = 0;
	virtual int GetHeight(void) const noexcept = 0;
	virtual void GPUFlush(void) = 0;
};

/// \~english the geometry seam (task K11 phase 3 / zircon Z24 B3b): the
/// DEVICE-LEVEL geometry manager — buffers and pipelines OUTLIVE frames, so
/// they live behind this interface next to the swapchain, while the
/// FRAME-LEVEL draw commands live on ktkIRenderFramePassContext below. All
/// resources are addressed through OPAQUE VALUE HANDLES (a generation-tagged
/// index into the backend's own table): no backend pointer, no NRI/D3D12/vk
/// type ever crosses the module boundary (the Z5 rule). A handle is valid
/// from its create until its destroy; using a stale or foreign handle is a
/// programmer error — the backend guards it loudly and degrades, never
/// crashes on it.
using ktkRenderGeometryBufferHandle = kun_ktk uint32_t;
using ktkRenderGeometryPipelineHandle = kun_ktk uint32_t;

/// \~english the invalid-handle sentinel (never a live handle)
static const ktkRenderGeometryBufferHandle
	kInvalidRenderGeometryBufferHandle = 0xFFFFFFFFu;
static const ktkRenderGeometryPipelineHandle
	kInvalidRenderGeometryPipelineHandle = 0xFFFFFFFFu;

/// \~english what a created buffer will be bound as (bit set — a buffer may
/// serve several usages; the backend picks a compatible memory type).
/// kStorage serves read-write shader access (UAV); kIndirect marks the
/// buffer consumable by indirect draw/dispatch argument reads; kReadback
/// changes the CPU-side memory location to readback heap (the Read_Buffer
/// contract — without it buffers live in upload memory); kDevice changes
/// the memory location to GPU-local (the only legal location for UAV
/// storage — D3D12 forbids unordered access on upload heaps; Upload_Buffer
/// / Read_Buffer are invalid on a device-local buffer, a loud false);
/// kShaderRead serves READ-ONLY shader access (SRV — legal on upload
/// memory, the host-uploaded read-only tables)
enum class eRenderGeometryBufferUsage : kun_ktk uint8_t
{
	kVertex = 1 << 0,
	kIndex = 1 << 1,
	kConstant = 1 << 2,
	kStorage = 1 << 3,
	kIndirect = 1 << 4,
	kReadback = 1 << 5,
	kDevice = 1 << 6,
	kShaderRead = 1 << 7
};
KOTEK_IMPLEMENTATION_ENUM_FLAG_OPERATORS(eRenderGeometryBufferUsage,
	kun_ktk uint8_t);

/// \~english the index element width of an index buffer
enum class eRenderGeometryIndexFormat : kun_ktk uint8_t
{
	kUint16,
	kUint32
};

/// \~english the element format of one vertex attribute (the meshlet path's
/// position/normal/visibility-id set; grows additively)
enum class eRenderGeometryVertexFormat : kun_ktk uint8_t
{
	kFloat3,
	kFloat4,
	kUint1
};

/// \~english the color-attachment format a pipeline is compiled for (today
/// the NRI swap chain is BT709_G22_8BIT = RGBA8 unorm; the caller spells the
/// enum, the backend maps it — no backend format type crosses the boundary)
enum class eRenderGeometryColorFormat : kun_ktk uint8_t
{
	kRGBA8Unorm,
	kR32Uint
};

/// \~english optional depth-attachment format (kNone preserves the old
/// color-only pipeline contract)
enum class eRenderGeometryDepthFormat : kun_ktk uint8_t
{
	kNone,
	kD32Float
};

/// depth test used by a depth-capable pipeline; writes default ON so the
/// existing depth-prepass contract is unchanged
enum class eRenderGeometryDepthCompareOp : kun_ktk uint8_t
{
	kLess,
	kEqual
};

using ktkRenderGeometryTextureHandle = kun_ktk uint32_t;
using ktkRenderGeometryTextureViewHandle = kun_ktk uint32_t;
static const ktkRenderGeometryTextureHandle
	kInvalidRenderGeometryTextureHandle = 0xFFFFFFFFu;
static const ktkRenderGeometryTextureViewHandle
	kInvalidRenderGeometryTextureViewHandle = 0xFFFFFFFFu;

enum class eRenderGeometryTextureViewType : kun_ktk uint8_t
{
	kShaderResource,
	kRenderTarget,
	kDepthStencil
};

enum class eRenderGeometryTextureBarrierLayout : kun_ktk uint8_t
{
	kShaderResource,
	kColorAttachment,
	kDepthAttachment,
	/// a newly created texture's initial layout; discards previous contents
	kUndefined
};

struct ktkRenderGeometryTextureDesc
{
	kun_ktk uint32_t m_width = 0;
	kun_ktk uint32_t m_height = 0;
	eRenderGeometryColorFormat m_color_format = eRenderGeometryColorFormat::kRGBA8Unorm;
	eRenderGeometryDepthFormat m_depth_format = eRenderGeometryDepthFormat::kNone;
};

struct ktkRenderGeometryTextureViewDesc
{
	ktkRenderGeometryTextureHandle m_texture = kInvalidRenderGeometryTextureHandle;
	eRenderGeometryTextureViewType m_type = eRenderGeometryTextureViewType::kShaderResource;
	eRenderGeometryColorFormat m_color_format = eRenderGeometryColorFormat::kRGBA8Unorm;
	eRenderGeometryDepthFormat m_depth_format = eRenderGeometryDepthFormat::kNone;
};

/// \~english the buffer barrier vocabulary of the compute path (task K11
/// phase 4 / zircon Z24 B3c): the narrow access/stage pair set the cull
/// pipeline needs — the backend maps these onto its own barrier bits, no
/// backend type crosses the boundary
enum class eRenderGeometryBarrierAccess : kun_ktk uint8_t
{
	kNone,             /// no access (the "don't care" stage edge)
	kStorage,          /// read-write shader access (UAV)
	kIndirectArgument, /// indirect draw/dispatch argument reads
	kCopySource,       /// copy reads
	kCopyDestination,  /// copy writes
	kShaderRead        /// read-only shader access (SRV)
};

enum class eRenderGeometryBarrierStage : kun_ktk uint8_t
{
	kNone,
	kCompute,  /// compute shader work
	kCopy,     /// copy engine work
	kIndirect, /// indirect argument consumption
	kAll       /// the lazy all-stages umbrella (barriers only)
};

/// \~english one compiled shader stage's bytecode (DXIL today — the caller
/// owns the blob's lifetime through the create call; the backend copies what
/// it needs during creation)
struct ktkRenderGeometryShaderDesc
{
	const void* m_p_bytecode = nullptr;
	kun_ktk uint32_t m_size_bytes = 0;
	/// \~english the entry point symbol (e.g. "vs_main"); nullptr = the
	/// backend's default entry name
	const char* m_p_entry_point = nullptr;
};

/// \~english one vertex attribute of the (single, interleaved) vertex
/// stream the v1 pipeline understands
struct ktkRenderGeometryVertexAttributeDesc
{
	/// \~english the shader input semantic ("POSITION", "NORMAL", ...)
	const char* m_p_semantic_name = nullptr;
	kun_ktk uint32_t m_semantic_index = 0;
	eRenderGeometryVertexFormat m_format = eRenderGeometryVertexFormat::kFloat3;
	/// \~english the byte offset inside the vertex stride
	kun_ktk uint32_t m_offset_bytes = 0;
};

/// \~english the graphics pipeline description of the v1 draw: one
/// vertex+pixel pair through one interleaved vertex stream onto one color
/// attachment. Deliberately narrow — it grows with what the real passes need
/// (depth, culling modes, mesh stages); nothing backend-specific is
/// expressible here.
struct ktkRenderGeometryPipelineDesc
{
	ktkRenderGeometryShaderDesc m_vertex_shader;
	ktkRenderGeometryShaderDesc m_pixel_shader;
	const ktkRenderGeometryVertexAttributeDesc* m_p_attributes = nullptr;
	kun_ktk uint32_t m_attribute_count = 0;
	/// \~english the interleaved vertex stride in bytes
	kun_ktk uint32_t m_vertex_stride_bytes = 0;
	eRenderGeometryColorFormat m_color_format = eRenderGeometryColorFormat::kRGBA8Unorm;
	eRenderGeometryDepthFormat m_depth_format = eRenderGeometryDepthFormat::kNone;
	eRenderGeometryDepthCompareOp m_depth_compare = eRenderGeometryDepthCompareOp::kLess;
	bool m_depth_write = true;
	/// \~english the number of READ-ONLY texture SRV bindings (t0..t(N-1),
	/// <= the backend's named capacity; 0 preserves the old no-SRV contract)
	kun_ktk uint32_t m_shader_resource_count = 0;
	/// \~english READ-ONLY structured-buffer SRVs whose t registers FOLLOW
	/// the textures (tN..t(N+M-1)); one nonzero stride per binding
	kun_ktk uint32_t m_structured_buffer_count = 0;
	const kun_ktk uint32_t* m_p_structured_buffer_strides = nullptr;
	/// \~english the size of the push-constant (root-constant) block visible
	/// to BOTH stages at register(b0) — 0 = no push constants. A multiple of
	/// 4, <= 256 bytes (the D3D12 root-constant discipline)
	kun_ktk uint32_t m_push_constant_bytes = 0;
};

/// \~english the compute pipeline description (task K11 phase 4 / zircon
/// Z24 B3c): one compute shader over a fixed table of read-write storage
/// buffer bindings (u0..u(N-1), byte-address form — the kernel loads/stores
/// with explicit offsets, no element-type coupling) plus the optional
/// push-constant block at register(b0) visible to the compute stage. The
/// backend owns the descriptor set over the table; the caller updates
/// bindings per frame through ktkIRenderFramePassContext and dispatches.
/// Nothing backend-specific is expressible here.
struct ktkRenderGeometryComputePipelineDesc
{
	ktkRenderGeometryShaderDesc m_compute_shader;
	/// \~english the number of storage buffer bindings the kernel declares
	/// (u0..u(N-1)); <= the backend's named capacity
	kun_ktk uint32_t m_storage_buffer_count = 0;
	/// \~english bit N set: binding N is READ-ONLY (the ByteAddressBuffer /
	/// SRV form — legal on host-uploaded memory); bit clear: read-write
	/// (RWByteAddressBuffer / UAV — GPU-local memory only, the D3D12
	/// upload-heap UAV rule)
	kun_ktk uint32_t m_read_only_storage_mask = 0;
	/// \~english the push-constant size in bytes, 0 = none; a multiple of 4,
	/// <= 256 (the D3D12 root-constant discipline)
	kun_ktk uint32_t m_push_constant_bytes = 0;
};

/// \~english the device-level geometry manager (task K11 phase 3 / zircon
/// Z24 B3b): buffers and pipelines outlive frames, so they are created and
/// destroyed here — OUTSIDE the frame discipline — while the frame-level
/// bind/draw commands live on ktkIRenderFramePassContext. Implemented by the
/// active backend (kotek.render.nri today); a backend without geometry
/// support simply never registers an instance. All state is owned by the
/// instance (the no-statics rule) so a whole-module replacement through the
/// ktkI* locator stays safe.
class ktkIRenderGeometryManager
{
public:
	virtual ~ktkIRenderGeometryManager(void) {}

	/// \~english binds the manager to the render device of the running
	/// backend; called once by the backend's module entry after the device
	/// exists
	virtual void Initialize(ktkIRenderDevice* p_render_device) = 0;

	/// \~english releases every live buffer and pipeline (the caller
	/// guarantees the GPU is idle — module shutdown order)
	virtual void Shutdown(void) = 0;

	/// \~english creates a buffer of the given size for the given usages;
	/// the invalid sentinel on failure (loud log, never an abort — user
	/// content must not crash the boot)
	virtual ktkRenderGeometryBufferHandle Create_Buffer(
		kun_ktk uint64_t size_bytes,
		eRenderGeometryBufferUsage usage) = 0;

	/// \~english destroys a buffer created by Create_Buffer; the invalid
	/// handle and stale/foreign handles are a loud no-op (the guard, not a
	/// crash)
	virtual void Destroy_Buffer(
		ktkRenderGeometryBufferHandle handle) = 0;

	/// \~english optional texture/depth surface support (additive; existing
	/// backends keep returning the invalid sentinel)
	virtual ktkRenderGeometryTextureHandle Create_Texture(
		const ktkRenderGeometryTextureDesc&)
	{
		return kInvalidRenderGeometryTextureHandle;
	}
	virtual void Destroy_Texture(ktkRenderGeometryTextureHandle) {}
	virtual ktkRenderGeometryTextureViewHandle Create_Texture_View(
		const ktkRenderGeometryTextureViewDesc&)
	{
		return kInvalidRenderGeometryTextureViewHandle;
	}
	virtual void Destroy_Texture_View(ktkRenderGeometryTextureViewHandle) {}

	/// \~english CPU -> GPU upload: SYNCHRONOUS and IMMEDIATE (the backend
	/// writes through host-visible upload memory; the bytes are readable by
	/// the GPU from the NEXT submitted frame, no fence the caller must
	/// wait). false when the handle is stale/foreign or the range does not
	/// fit the buffer
	virtual bool Upload_Buffer(ktkRenderGeometryBufferHandle handle,
		kun_ktk uint64_t offset_bytes, const void* p_bytes,
		kun_ktk uint64_t size_bytes) = 0;

	/// \~english creates a graphics pipeline from compiled bytecode (DXIL
	/// today); the invalid sentinel on failure (loud log). The caller owns
	/// the blobs' lifetime through this call
	virtual ktkRenderGeometryPipelineHandle Create_Pipeline(
		const ktkRenderGeometryPipelineDesc& desc) = 0;

	/// \~english destroys a pipeline created by Create_Pipeline; invalid /
	/// stale handles are a loud no-op
	virtual void Destroy_Pipeline(
		ktkRenderGeometryPipelineHandle handle) = 0;

	/// \~english creates a compute pipeline (task K11 phase 4 / zircon Z24
	/// B3c) from compiled DXIL bytecode over a fixed storage-binding table;
	/// the invalid sentinel on failure (loud log). The backend owns the
	/// pipeline's descriptor set — the frame context updates bindings and
	/// dispatches. Default: backends without compute support return the
	/// invalid sentinel (the additive contract — existing implementers keep
	/// compiling)
	virtual ktkRenderGeometryPipelineHandle Create_Compute_Pipeline(
		const ktkRenderGeometryComputePipelineDesc&)
	{
		return kInvalidRenderGeometryPipelineHandle;
	}

	/// \~english CPU readback of a kReadback buffer (task K11 phase 4 /
	/// zircon Z24 B3c): SYNCHRONOUS map-copy, valid only when the GPU is
	/// done with the buffer (the caller fences — the swapchain's frame
	/// pacing guarantees N-frames-old copies are complete). false on a
	/// stale handle / a non-readback buffer / a bad range
	virtual bool Read_Buffer(ktkRenderGeometryBufferHandle,
		kun_ktk uint64_t, void*, kun_ktk uint64_t)
	{
		return false;
	}
};

/// \~english the narrow frame surface of a pass-driven present (task K11
/// phase 2 / zircon Z5 P4): a host assembles a list of frame passes and
/// hands it to ktkIRenderSwapchain::Present_With_Passes; the backend runs
/// its whole frame discipline itself (fence pacing, acquire, barriers,
/// submit, present) and lets every pass record through this context while
/// the back buffer is in a renderable state. The context is the ONLY
/// object a pass may touch — it exposes explicit operations instead of
/// backend types, so no NRI/D3D12/vk type ever crosses the module
/// boundary (the kotek.render.nri module-boundary rule).
///
/// Design note: a pure C++ interface like every ktkI* in this header,
/// not a C-ABI function table — kotek's module discipline is
/// interface-based, and the context instance lives on the backend's stack
/// for one frame only, so no heap object and no ownership ever crosses
/// the boundary. Grows additively with the operations future passes need
/// (draws, pipeline binds).
class ktkIRenderFramePassContext
{
public:
	virtual ~ktkIRenderFramePassContext(void) {}

	/// \~english records a full-back-buffer clear to the given color (the
	/// backend opens one rendering section with a clear load-op and closes
	/// it). Only callable from inside ktkIRenderFramePass::Record.
	virtual void ClearColor(float r, float g, float b, float a) = 0;

	/// \~english the frame's draw commands (task K11 phase 3 / zircon Z24
	/// B3b) — only callable from inside ktkIRenderFramePass::Record, between
	/// Begin_Render_Pass and End_Render_Pass, in the natural order: pipeline,
	/// push constants, vertex/index buffers, draw. The backend resolves the
	/// opaque handles through its geometry manager and records into the open
	/// command list; a stale/foreign handle or an out-of-order call is a
	/// loud no-op for that command, never a crash mid-frame.

	/// \~english opens a rendering section over the acquired back buffer
	/// with a LOAD load-op (the previous passes' output is preserved —
	/// order the clear pass BEFORE the drawing passes)
	virtual void Begin_Render_Pass(void) = 0;
	/// \~english closes the rendering section opened by Begin_Render_Pass
	virtual void End_Render_Pass(void) = 0;

	/// \~english optional offscreen color/depth attachments with a clear
	/// value (additive; the backend implements only what it supports)
	virtual void Begin_Render_Pass_With_Attachments(
		ktkRenderGeometryTextureViewHandle,
		ktkRenderGeometryTextureViewHandle, const float[4])
	{
	}
	/// \~english opens the acquired back buffer with LOAD color+depth; use a
	/// depth-capable pipeline (EQUAL/read-only for a visibility resolve)
	virtual void Begin_Render_Pass_With_Back_Buffer_Depth(
		ktkRenderGeometryTextureViewHandle)
	{
	}
	/// \~english binds one READ-ONLY texture SRV at the graphics pipeline's
	/// declared binding index (tN), after Set_Pipeline
	virtual void Set_Graphics_Shader_Resource(kun_ktk uint32_t,
		ktkRenderGeometryTextureViewHandle)
	{
	}
	/// \~english binds one READ-ONLY structured-buffer SRV at the declared
	/// structured index (its t register follows the pipeline's textures)
	virtual void Set_Graphics_Structured_Buffer(kun_ktk uint32_t,
		ktkRenderGeometryBufferHandle, kun_ktk uint64_t, kun_ktk uint64_t,
		kun_ktk uint32_t)
	{
	}
	/// \~english texture layout transition (before/after)
	virtual void Barrier_Texture(ktkRenderGeometryTextureHandle,
		eRenderGeometryTextureBarrierLayout, eRenderGeometryTextureBarrierLayout)
	{
	}

	/// \~english binds a pipeline created by the geometry manager
	virtual void Set_Pipeline(
		ktkRenderGeometryPipelineHandle pipeline) = 0;

	/// \~english uploads the push-constant block declared at the pipeline's
	/// creation (register(b0), both stages) for the draws that follow
	virtual void Set_Push_Constants(const void* p_data,
		kun_ktk uint32_t size_bytes) = 0;

	/// \~english binds a vertex buffer at the given slot (v1: the single
	/// interleaved stream, slot 0)
	virtual void Set_Vertex_Buffer(ktkRenderGeometryBufferHandle buffer,
		kun_ktk uint64_t offset_bytes, kun_ktk uint32_t stride_bytes,
		kun_ktk uint32_t slot) = 0;

	/// \~english binds an index buffer
	virtual void Set_Index_Buffer(ktkRenderGeometryBufferHandle buffer,
		kun_ktk uint64_t offset_bytes,
		eRenderGeometryIndexFormat format) = 0;

	/// \~english records an indexed draw
	virtual void Draw_Indexed(kun_ktk uint32_t index_count,
		kun_ktk uint32_t instance_count, kun_ktk uint32_t first_index,
		kun_ktk int32_t vertex_offset,
		kun_ktk uint32_t first_instance) = 0;

	/// \~english the compute + copy + indirect vocabulary (task K11 phase 4
	/// / zircon Z24 B3c) — recorded OUTSIDE a render pass (the cull segment
	/// before Begin_Render_Pass): compute pipeline over the geometry
	/// manager's storage-binding table, buffer copies, and the indirect
	/// draw. The backend resolves opaque handles and guards every call (a
	/// stale handle or an out-of-sequence call is a loud no-op for that
	/// command); the defaults keep backends without compute support
	/// compiling — they simply record nothing.
	///
	/// The natural order per frame: Set_Compute_Pipeline,
	/// Set_Compute_Storage_Buffer xN, Set_Compute_Push_Constants,
	/// Dispatch; Barrier_Buffer between GPU-written storage and its
	/// consumption (indirect arguments / a copy source); Copy_Buffer for
	/// the readback hop; then Begin_Render_Pass ... Draw_Indexed_Indirect
	/// ... End_Render_Pass. Two dispatches back-to-back with the same
	/// storage buffer bound synchronize implicitly (the UAV contract) — an
	/// explicit barrier is only needed where the ACCESS KIND changes
	/// (storage -> indirect-argument / copy-source).

	/// \~english binds a compute pipeline (created by Create_Compute_Pipeline)
	virtual void Set_Compute_Pipeline(ktkRenderGeometryPipelineHandle)
	{
	}

	/// \~english updates one storage binding (u<binding_index>) of the
	/// bound compute pipeline to the buffer view [offset, offset+size) —
	/// the backend caches the view, only recreating it when the binding
	/// actually changes
	virtual void Set_Compute_Storage_Buffer(kun_ktk uint32_t,
		ktkRenderGeometryBufferHandle, kun_ktk uint64_t, kun_ktk uint64_t)
	{
	}
	/// \~english structured-buffer form of the same binding (a nonzero
	/// element stride); read-only/read-write selection stays pipeline-defined
	virtual void Set_Compute_Structured_Buffer(kun_ktk uint32_t,
		ktkRenderGeometryBufferHandle, kun_ktk uint64_t, kun_ktk uint64_t,
		kun_ktk uint32_t)
	{
	}

	/// \~english uploads the compute pipeline's push-constant block for the
	/// dispatches that follow
	virtual void Set_Compute_Push_Constants(const void*,
		kun_ktk uint32_t)
	{
	}

	/// \~english dispatches the bound compute pipeline x*y*z threads
	virtual void Dispatch(kun_ktk uint32_t, kun_ktk uint32_t, kun_ktk uint32_t)
	{
	}

	/// \~english a buffer barrier: the GPU work ordered before the call has
	/// finished accessing the buffer the way "before" says before the GPU
	/// touches it the way "after" says (the access-kind transition the
	/// indirect/copy consumption needs)
	virtual void Barrier_Buffer(ktkRenderGeometryBufferHandle,
		eRenderGeometryBarrierAccess before_access,
		eRenderGeometryBarrierAccess after_access,
		eRenderGeometryBarrierStage before_stage,
		eRenderGeometryBarrierStage after_stage)
	{
	}

	/// \~english records a buffer-to-buffer copy (the readback hop)
	virtual void Copy_Buffer(ktkRenderGeometryBufferHandle dst,
		kun_ktk uint64_t dst_offset, ktkRenderGeometryBufferHandle src,
		kun_ktk uint64_t src_offset, kun_ktk uint64_t size_bytes)
	{
	}

	/// \~english an indexed indirect draw: "buffer" holds max_draw_count
	/// command records of "stride" bytes (the backend's DrawIndexed command
	/// layout); the GPU reads the executed count from count_buffer (32-bit
	/// uint at count_buffer_offset) — the compacted-cull discipline. Only
	/// callable between Begin_Render_Pass and End_Render_Pass
	virtual void Draw_Indexed_Indirect(ktkRenderGeometryBufferHandle,
		kun_ktk uint64_t offset_bytes, kun_ktk uint32_t max_draw_count,
		kun_ktk uint32_t stride_bytes, ktkRenderGeometryBufferHandle,
		kun_ktk uint64_t count_buffer_offset_bytes)
	{
	}

	/// \~english the acquired back-buffer size (the projection the pass
	/// builds needs the real aspect; no backend type is exposed for it)
	virtual kun_ktk uint32_t Get_Back_Buffer_Width(void) const = 0;
	virtual kun_ktk uint32_t Get_Back_Buffer_Height(void) const = 0;
};

/// \~english one recordable frame pass — the pass-driven counterpart of
/// the built-in frame inside ktkIRenderSwapchain::Present. The swapchain
/// calls Record once per frame, in list order, while its command list is
/// open for rendering. Implementations hold POD/handles only (the
/// reload-safety laws of the zircon passes libraries).
class ktkIRenderFramePass
{
public:
	virtual ~ktkIRenderFramePass(void) {}

	virtual void Record(ktkIRenderFramePassContext* p_context) = 0;

	/// \~english the name the pass registered under (logs, the pass-set
	/// resolution chain)
	virtual const char* Get_Name(void) const noexcept = 0;
};

class ktkIRenderSwapchain
{
public:
	virtual ~ktkIRenderSwapchain(void) {}

	virtual void Initialize(ktkIRenderDevice* p_render_device
	) = 0;

	virtual void Shutdown(ktkIRenderDevice* p_render_device
	) = 0;

	virtual void Resize(
		ktkIRenderDevice* p_render_device, int width, int height,
		bool vsync
	) = 0;

	virtual void Present(
		ktkMainManager* p_main_manager,
		ktkIRenderDevice* p_render_device
	) = 0;

	/// \~english pass-driven present (task K11 phase 2 / zircon Z5 P4,
	/// additive): the same frame discipline as Present, but the rendering
	/// section between the back-buffer transitions is recorded by the
	/// given passes in order through a backend-owned
	/// ktkIRenderFramePassContext. The default keeps Present's built-in
	/// frame so backends without pass support and every existing caller
	/// are unaffected; an override must treat nullptr/0 passes exactly
	/// like Present.
	virtual void Present_With_Passes(
		ktkMainManager* p_main_manager,
		ktkIRenderDevice* p_render_device,
		ktkIRenderFramePass* const* /*pp_passes*/,
		kun_ktk uint32_t /*pass_count*/
	)
	{
		this->Present(p_main_manager, p_render_device);
	}
};

struct ktkRenderGpuStats
{
	kun_ktk uint64_t m_texture_memory_used;
	kun_ktk uint64_t m_render_target_memory_used;
	kun_ktk uint64_t m_transient_vertex_memory_used;
	kun_ktk uint64_t m_transient_index_memory_used;
	kun_ktk uint32_t m_dynamic_vertex_buffer_count;
	kun_ktk uint32_t m_dynamic_index_buffer_count;
	kun_ktk uint32_t m_vertex_buffer_count;
	kun_ktk uint32_t m_index_buffer_count;
	kun_ktk uint32_t m_texture_count;
	kun_ktk uint32_t m_frame_buffer_count;
	kun_ktk uint32_t m_program_count;
	kun_ktk uint32_t m_shader_count;
	kun_ktk uint32_t m_uniform_count;
};

class ktkIRenderResourceManager
{
public:
	virtual ~ktkIRenderResourceManager(void) {}

	// TODO: change signature on
	// void
	// TODO: think about dynamic
	// memory if we are exceeded
	// we can use more memory
	// and etc
	virtual void Initialize(
		ktkIRenderDevice* p_raw_device,
		ktkIRenderSwapchain* p_raw_swapchain,
		kun_ktk size_t memory_size = 1024 * 1024 * 32
	) = 0;

	// TODO: change signature on
	// void
	virtual void Shutdown(ktkIRenderDevice* p_raw_device) = 0;

	// doesn't create 'any' resource it just fills data

	virtual bool Load_Geometry(
		const ktk_filesystem_path& path_to_file,
		float* p_vertecies,
		kun_ktk size_t vertecies_count,
		float* p_uv,
		kun_ktk size_t uv_count
	) = 0;

	virtual bool Load_Geometry(
		const ktk_filesystem_path& path_to_file,
		unsigned char* p_vertecies,
		kun_ktk size_t vertecies_raw_size,
		unsigned char* p_uv,
		kun_ktk size_t uv_raw_size
	) = 0;

	virtual void Resize(
		ktkIRenderDevice* p_raw_device,
		ktkIRenderSwapchain* p_raw_swapchain
	) = 0;

	/// @brief \~english called once per frame by the user's renderer so the
	/// backend manager can upload/update its internal resources; backends
	/// that need per-frame updates override it, the rest keep the no-op
	virtual void Update(void) {}

	virtual kun_render ktkRenderStats*
	Get_Statistic(kun_core eRenderStatistics type) noexcept = 0;

	/// @brief \~english backend-owned frame counters. The default keeps
	/// existing backends/source-compatible user implementations valid:
	/// unsupported statistics clear the output and return false.
	virtual bool Get_GpuStats(ktkRenderGpuStats& out_stats) noexcept
	{
		out_stats = {};
		return false;
	}
};

class ktkIRenderGraphResourceManager
{
public:
	virtual ~ktkIRenderGraphResourceManager(void) {}

	virtual void Initialize() = 0;
	virtual void Shutdown(void) = 0;
};

class ktkIRenderImgui
{
public:
	virtual ~ktkIRenderImgui(void) {}

	// TODO: change signature on
	// void
	virtual void initialize(ktkMainManager& main_manager
	) noexcept = 0;

	// TODO: change signature on
	// void
	virtual void shutdown(ktkIRenderDevice* p_raw_device
	) noexcept = 0;
};

class ktkIRenderGraph
{
public:
	virtual ~ktkIRenderGraph(void) {}

	virtual void
	Initialize(kun_core ktkMainManager* p_main_manager, kun_core ktkIRenderResourceManager*) = 0;
	virtual void Shutdown(void) = 0;

	virtual bool Is_Initialized(void) const noexcept = 0;
};

class ktkIRenderer
{
public:
	virtual ~ktkIRenderer(void) {}
	virtual void draw(void) = 0;
	virtual void Shutdown(void) = 0;
	virtual void Resize(void) = 0;
	virtual const char* Get_Name(void) const noexcept = 0;
};

// todo: rename it

// todo: probably should delete
// in order to avoid duplication
const ktkFileHandleType kFileSystemInvalidFileHandleType =
	ktkFileHandleType(-1);

class ktkIFileSystem
{
public:
	virtual ~ktkIFileSystem(void) {}

	/*
kun_ktk uint8_t* p_priority_list,
kun_ktk uint8_t priority_list_size,
eFileSystemFeatureType features,
kun_ktk uint32_t stream_buffer_length,
kun_ktk uint16_t simultaneously_opened_files_count
*/
	virtual void Initialize(ktkIFrameworkConfig* p_config) = 0;

	virtual void Shutdown(void) = 0;
	virtual bool Is_Exists(
		const ktk_filesystem_path& path,
		bool is_relative_path = false
	) const noexcept = 0;

	/*  */
	virtual void Create_Directory(
		const ktk_filesystem_path& path,
		eFolderVisibilityType type
	) = 0;

	/* SINGLE SHOT READ&WRITE */

	/// @brief \~english single-shot read into the caller's
	/// buffer. Contract (B0): a missing or unreadable file is NOT
	/// an assert — the call returns false, logs one warning line
	/// and sets length_of_buffer to 0, so callers' Is_Exists
	/// pre-checks are optional (keep one only when even the
	/// warning is unwanted). If the file is bigger than the
	/// provided buffer the call returns false and
	/// length_of_buffer receives the REQUIRED size — the buffer
	/// pointer is never redirected to any internal scratch
	/// storage (probe with Get_FileSize(path) or retry with a
	/// bigger buffer; use the streaming API for big data). On
	/// success p_buffer holds the content, length_of_buffer the
	/// real read size, and a '\0' terminator is written when the
	/// buffer has room for it.
	/// @param path_to_file
	/// @param p_buffer
	/// @param length_of_buffer
	/// @param priority
	/// @param features
	/// @return
	virtual bool Read_File(
		const ktk_filesystem_path& path_to_file,
		kun_ktk uint8_t*& p_buffer,
		kun_ktk size_t& length_of_buffer,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto,
		eFileSystemFeatureType features =
			eFileSystemFeatureType::kNone
	) noexcept = 0;

	virtual bool Read_File(
		const ktk_filesystem_path& path_to_file,
		char*& p_buffer,
		kun_ktk size_t& length_of_buffer,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto,
		eFileSystemFeatureType features =
			eFileSystemFeatureType::kNone
	) = 0;

	virtual bool Write_File(
		const ktk_filesystem_path& path_to_file,
		const kun_ktk uint8_t* p_buffer,
		kun_ktk size_t length_of_buffer,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto,
		eFileSystemFeatureType featurs =
			eFileSystemFeatureType::kNone
	) noexcept = 0;

	virtual bool Write_File(
		const ktk_filesystem_path& path_to_file,
		const char* p_buffer,
		kun_ktk size_t length_of_buffer,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto,
		eFileSystemFeatureType features =
			eFileSystemFeatureType::kNone
	) noexcept = 0;

	virtual bool Get_FileSize(
		const ktk_filesystem_path& path_to_file,
		kun_ktk size_t& result,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto
	) noexcept = 0;

	/* SINGLE SHOT READ&WRITE */

	/* STREAMING */

	/// @brief \~english opens a FORWARD-ONLY stream over the resolved
	/// backend (B3) — the override chain is walked like Read_File's
	/// (mounted packs first when the priority list says so, native as
	/// the fallback), and a native file is read through a live VFM
	/// mapping when the kVFMRead feature is in effect (the mapping is
	/// held for the stream's lifetime: map at Begin, unmap at End).
	///
	/// Contract: a missing file is user data, NOT an assert — the call
	/// returns kInvalidFileHandleType with ONE warning after every
	/// backend missed. The stream pool is bounded
	/// (KOTEK_DEF_FILESYSTEM_FSTREAM_POOL_SIZE); exhaustion is a loud
	/// error + invalid handle.
	///
	/// streaming_type: kAuto/kReadOnly = a read stream; kWriteOnly = an
	/// APPEND-ONLY write stream to a FRESH native file (the native
	/// backend only this phase — packs are read-only; the file is
	/// truncated/created at open); kReadAndWrite is not supported this
	/// phase (warning + invalid handle).
	///
	/// override_stream_reading_length: 0 = the backend's own step —
	/// KOTEK_DEF_FILESYSTEM_STREAM_STEP_SIZE on native/mapped, the pack
	/// entry's 64 KB compression block on pack streams (the block is the
	/// atomic step there and can not be subdivided, so the override is
	/// ignored for pack streams). Get_StreamingBufferLength reports the
	/// real step.
	///
	/// HDD discipline: a stream is a forward cursor with ONE outstanding
	/// sequential read — no seeks (seeking a stream is an error), the
	/// steps land on disk in order (a pack stream's blocks are
	/// contiguous inside the entry). Sync-sequential is this phase's
	/// floor; the read-ahead double-buffer (block N+1 in flight while
	/// the consumer decompresses block N) is the documented B-later
	/// up-scale, deliberately not built yet.
	///
	/// THREADING: the filesystem is single-threaded by design this phase
	/// (per-stream state is independent, but the pool and the pack
	/// mounts' shared file handles are not synchronized);
	/// force_be_called_from_one_thread_only pins all later calls on the
	/// handle to the creating thread (debug assert).
	virtual ktkFileHandleType Begin_Stream(
		const ktk_filesystem_path& path_to_file,
		kun_ktk uint32_t override_stream_reading_length = 0,
		bool force_be_called_from_one_thread_only = false,
		eFileSystemStreamingType streaming_type =
			eFileSystemStreamingType::kAuto,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto,
		eFileSystemFeatureType features =
			eFileSystemFeatureType::kNone
	) noexcept = 0;

	/// @brief \~english appends the string's bytes to a write stream
	/// (forwards to the buffer overload with input.size())
	virtual bool Write_Stream(
		ktkFileHandleType file_handle, kun_ktk ustring& input
	) noexcept = 0;

	/// @brief \~english appends bytes to a write stream:
	/// override_write_streaming_length != 0 writes exactly that many
	/// bytes, 0 writes the stream's step
	/// (Get_StreamingBufferLength). A short write is a data error: the
	/// stream fails loudly ONCE and every later call returns false
	/// until End_Stream. Writing to a read stream = false.
	virtual bool Write_Stream(
		ktkFileHandleType file_handle,
		const unsigned char* p_buffer,
		kun_ktk size_t override_write_streaming_length = 0
	) noexcept = 0;

	/// @brief \~english reads the next step of a read stream.
	/// length_of_streaming_buffer is in=capacity, out=bytes read; the
	/// capacity must fit the stream's step (a step is ATOMIC — a pack
	/// step is one whole compression block), a smaller buffer is a
	/// caller error (warning + false, the cursor does not advance). A
	/// drained stream returns true with 0 bytes (EOF is not an error).
	/// A data error (a corrupt pack block, a short disk read) fails the
	/// stream loudly ONCE: false here and on every later call until
	/// End_Stream. Loop shape:
	/// while (Get_RemainingStreamsCount(h)) Read_Stream(h, buf, size);
	virtual bool Read_Stream(
		ktkFileHandleType file_handle,
		unsigned char* p_buffer,
		kun_ktk size_t& length_of_streaming_buffer
	) noexcept = 0;

	/// @brief \~english the default read step for the backends that have
	/// no block size of their own
	/// (KOTEK_DEF_FILESYSTEM_STREAM_STEP_SIZE)
	virtual kun_ktk uint32_t
	Get_DefaultStreamingBufferLength(void) const noexcept = 0;

	/// @brief \~english the stream's real step in bytes (the pack block
	/// size for pack streams); 0 on an invalid handle
	virtual kun_ktk uint32_t Get_StreamingBufferLength(
		ktkFileHandleType file_handle
	) const noexcept = 0;

	/// @brief \~english Read_Stream calls left until the stream is
	/// drained: ceil((total_size - position) / step). A read-stream
	/// concept — 0 on write streams and invalid handles.
	/// @param file_handle
	/// @return
	virtual kun_ktk size_t Get_RemainingStreamsCount(
		ktkFileHandleType file_handle
	) const noexcept = 0;

	/// @brief \~english total Read_Stream calls needed to drain the
	/// stream: ceil(total_size / step); 0 for an empty file, a write
	/// stream or an invalid handle
	virtual kun_ktk size_t Get_TotalStreamsCount(
		ktkFileHandleType file_handle
	) const noexcept = 0;

	/// @brief \~english closes the stream and returns its slot to the
	/// pool. ALWAYS safe: idempotent cleanup (a second call on an
	/// ended/invalid handle is a quiet no-op false), no state leaks —
	/// the native file handle closes, a held VFM mapping unmaps (the
	/// map/unmap balance counters stay balanced), pack streams hold no
	/// per-stream OS state.
	virtual bool End_Stream(ktkFileHandleType file_handle
	) noexcept = 0;

	/* STREAMING */

	virtual void Make_Path(
		ktk_filesystem_path& path,
		eFolderIndex index,
		bool is_relative = false
	) const noexcept = 0;
	virtual void Make_Path(
		ktk_cstring<KOTEK_DEF_MAXIMUM_OS_PATH_LENGTH>& path,
		eFolderIndex index,
		bool is_relative = false
	) const noexcept = 0;

	virtual ktkFileHandleType Open_File(
		const ktk_filesystem_path& path,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto,
		eFileSystemStreamingType type =
			eFileSystemStreamingType::kReadOnly
	) = 0;

	virtual bool Close_File(
		ktkFileHandleType handle,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto
	) = 0;

	virtual bool Write_File(
		ktkFileHandleType handle,
		const kun_ktk uint8_t* p_buffer,
		kun_ktk size_t length_of_buffer,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto
	) = 0;

	virtual bool Write_File(
		ktkFileHandleType handle,
		const char* p_buffer,
		kun_ktk size_t length_of_buffer,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto
	) = 0;

	virtual bool Get_FileSize(
		ktkFileHandleType handle,
		kun_ktk size_t& result,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto
	) = 0;

	virtual bool Seek(
		ktkFileHandleType handle,
		kun_ktk size_t offset,
		eFileSystemSeekType seek_type,
		eFileSystemPriorityType = eFileSystemPriorityType::kAuto
	) = 0;

	virtual bool Tell(
		ktkFileHandleType handle,
		kun_ktk size_t& result,
		eFileSystemPriorityType priority =
			eFileSystemPriorityType::kAuto
	) = 0;
};

enum eInputControllerType : int;
enum eInputAllKeys : int;

class ktkIInput
{
public:
	virtual ~ktkIInput(void) {}

	virtual void Initialize(eInputPlatformBackend backend) = 0;
	virtual void Shutdown(void) = 0;

	virtual bool Set_ControllerData(
		eInputControllerType controller_type,
		unsigned char data_field_index,
		float data
	) = 0;
	virtual float Get_ControllerData(
		eInputControllerType controller_type,
		unsigned char data_field_index
	) const = 0;

	virtual void
	Set_ControllerUpdate(eInputControllerType controller_type
	) = 0;

	/// @brief simplified
	/// version (but you can't
	/// unite that buttons as
	/// you do with enum flags
	/// with | bitshift
	/// operator) of
	/// Is_KeyPressed where you
	/// can use any key but only
	/// one per calling from
	/// eInputAllKeys enum
	/// @param controller_type
	/// specified controller,
	/// keep in mind that you
	/// need to specify enum for
	/// specified controller you
	/// can't pass kCK_A for
	/// controller which is
	/// 'mouse' otherwise you
	/// will get an assert
	/// @param key field from
	/// enum eInputAllKeys
	/// @return if key was
	/// pressed means true
	/// otherwise false. Pressed
	/// means that it checks
	/// only first frame when
	/// this method was
	/// requested in code after
	/// that checking they key
	/// can be checked for
	/// release or holding
	/// states.
	virtual bool Is_KeyPressed(
		eInputControllerType controller_type, eInputAllKeys key
	) const = 0;

	// TODO: add preprocessor
	// for frames count as
	// default arg
	virtual bool Is_KeyHolding(
		eInputControllerType controller_type,
		eInputAllKeys key,
		unsigned char frames = 16
	) const = 0;

	virtual bool Is_KeyReleased(
		eInputControllerType controller_type, eInputAllKeys key
	) const = 0;

	virtual const char* Get_TextInformationAboutController(
		eInputControllerType controller_type
	) = 0;

	/// @brief fills array with
	/// supported controllers
	/// @param p_array somewhere
	/// allocated unsigned char
	/// array with size =
	/// unsigned
	/// char[eInputControllerType::kControllerTotalAmountOfEnum]
	/// @param length_of_array
	/// length that user passes
	/// for validation if size
	/// was incorrect you will
	/// get an assertion
	/// @return if system has
	/// implementation of this
	/// method will return true
	/// and if was all okay
	/// generally otherwise
	/// false, in order to check
	/// the supported controller
	/// use eInputControllerType
	/// fields as look-up
	/// indexer and if field of
	/// your passed array was
	/// set to unsigned char(1)
	/// it means that controller
	/// is supported by engine
	virtual bool Get_SupportedControllers(
		unsigned char* p_array, unsigned char length_of_array
	) = 0;

	virtual const char* Get_PlatformBackendName(void) const = 0;

	/// @brief additive (task K26): the exe-side window backend
	/// (kotek.core.window.glfw) gates its input forwarding on the manager
	/// being initialized for the SAME backend — a GLFW callback must never
	/// feed an Unknown/WINAPI-initialized instance (Update_Controller
	/// asserts on a backend mismatch); the string name variant can't
	/// express that check. Default Unknown keeps user implementations
	/// source-compatible.
	virtual eInputPlatformBackend Get_PlatformBackend(void) const
	{
		return eInputPlatformBackend::kPlatformBackend_Unknown;
	}

	virtual bool WriteKeyAsStringToBuffer_IfPressed(
		eInputControllerType controller,
		char* p_buffer,
		kun_ktk size_t length_of_buffer
	) = 0;

	virtual bool WriteKeyAsStringToBuffer_IfHolding(
		eInputControllerType controller,
		char* p_buffer,
		kun_ktk size_t length_of_buffer
	) = 0;

	virtual bool WriteKeyAsStringToBuffer_IfReleased(
		eInputControllerType controller,
		char* p_buffer,
		kun_ktk size_t length_of_buffer
	) = 0;

	virtual void Update(void) = 0;

	// you need to use it in
	// message loop of window
	virtual void Update_Controller(void* p_args) = 0;

	virtual eInputControllerType
	Get_ControllerTypeByKey(eInputAllKeys key) const = 0;
};

class ktkIGameManager
{
public:
	virtual ~ktkIGameManager(void) {}

	virtual void Initialize(ktkMainManager* p_main_manager) = 0;
	virtual void Shutdown(ktkMainManager* p_main_manager) = 0;

	virtual ktkIRenderer* GetRenderer(void) const noexcept = 0;

	virtual void* GetWindowHandle(void) const noexcept = 0;
	virtual ktkProfiler* GetProfiler(void) const noexcept = 0;
	virtual int GetWindowWidth(void) const noexcept = 0;
	virtual int GetWindowHeight(void) const noexcept = 0;
	virtual ktkIConsole* GetConsole(void) const noexcept = 0;

	// @ returns USER render
	// resource manager it's not
	// kotek
	virtual void* GetRenderResourceManager(void
	) const noexcept = 0;
	virtual void* CreateSurface(
		ktkMainManager* p_main_manager,
		void* p_instance,
		const void* p_callbacks
	) = 0;
};

using console_user_callback_enum_translation_t =
	std::function<int(std::string_view)>;

// the aliases live in KUN_KOTEK ktk (like in the original kotek_console.h),
// so the Core namespace must be closed and reopened around them
KOTEK_END_NAMESPACE_CORE

KOTEK_BEGIN_NAMESPACE_KTK

// TODO: create wrapper for std::variant!!!
// @brief \~english argument types that a console command can accept;
// lives in the API module (not in the console implementation) because
// ktkIConsole exposes command execution with these types
using console_command_variant_t = std::variant<
	kun_ktk int64_t,
	kun_ktk int32_t,
	kun_ktk int16_t,
	kun_ktk int8_t,
	kun_ktk uint64_t,
	kun_ktk uint32_t,
	kun_ktk uint16_t,
	kun_ktk uint8_t,
	kun_ktk entity_t,
	ktk_cstring<1024>,
	ktk_cstring<512>,
	ktk_cstring<256>,
	ktk_cstring<128>,
	ktk_cstring<64>,
	ktk_cstring<32>,
	ktk_cstring<16>,
	ktk_cstring<8>,
	ktk_cstring<4>,
	ktk_cstring<2>,
	ktk_cstring<1>,
	ktk_cstring<2048>,
	kun_kotek static_path_t,
	const char*,
	ktk_cstring_view,
	std::monostate>;

using console_command_base_t = ktk_vector<
	console_command_variant_t,
	KOTEK_DEF_CONSOLE_FUNCTION_MAX_ARGUMENT_COUNT>;

using console_command_args_t = const console_command_base_t&;
using console_command_signature_function_t = bool(const console_command_base_t&);

// C++11-safe construction for bounded vectors whose legacy configuration has
// no initializer-list constructor. Every argument keeps its exact variant type.
template <typename... Args>
console_command_base_t make_console_command_args(Args&&... args)
{
	console_command_base_t result;
	const int expand[] = {0,
		(result.emplace_back(std::forward<Args>(args)), 0)...};
	(void)expand;
	return result;
}

KOTEK_END_NAMESPACE_KTK

KOTEK_BEGIN_NAMESPACE_CORE

class ktkIConsole
{
public:
	virtual ~ktkIConsole() {}

	virtual void Initialize(
		const console_user_callback_enum_translation_t& uc
	) = 0;
	virtual void Shutdown(void) = 0;

	virtual bool Push_Command(const char* p_text) = 0;
	virtual bool Execute_Command(const char* p_text) = 0;

	virtual void Push_Command(
		ktk::enum_base_t id,
		ktk::console_command_args_t data = {}
	) noexcept = 0;
	virtual void Execute_Command(
		ktk::enum_base_t id,
		ktk::console_command_args_t data = {}
	) noexcept = 0;

	virtual void Flush(void) = 0;
};

class ktkIProfiler
{
public:
	virtual ~ktkIProfiler(void) {}

	virtual void Initialize(void) = 0;
	virtual void Shutdown(void) = 0;

	virtual void FrameMark(void) = 0;
};

class ktkIProfilerCPU
{
public:
	virtual ~ktkIProfilerCPU(void) {}
	virtual void Initialize(void) = 0;
	virtual void Shutdown(void) = 0;
};

class ktkIProfilerGPU
{
public:
	virtual ~ktkIProfilerGPU(void) {}
	virtual void Initialize(void) = 0;
	virtual void Shutdown(void) = 0;
};

class ktkIFrameworkConfig
{
public:
	virtual ~ktkIFrameworkConfig(void) {}

	virtual void Initialize() = 0;
	virtual void Shutdown(void) = 0;

	virtual bool IsFeatureEnabled(eEngineFeature id
	) const noexcept = 0;
	virtual bool IsFeatureEnabled(eEngineFeatureRender id
	) const noexcept = 0;
	virtual bool IsFeatureEnabled(eEngineFeatureRenderer id
	) const noexcept = 0;
	virtual bool IsFeatureEnabled(eEngineFeatureSDK id
	) const noexcept = 0;
	virtual bool IsFeatureEnabled(eEngineFeatureWindow id
	) const noexcept = 0;
	virtual bool
	IsFeatureEnabled(eEngineFeatureRendererVendor id
	) const noexcept = 0;

	virtual void SetFeatureStatus(
		eEngineFeature id, bool status
	) noexcept = 0;
	virtual void SetFeatureStatus(
		eEngineFeatureRender id, bool status
	) noexcept = 0;
	virtual void SetFeatureStatus(
		eEngineFeatureRenderer id, bool status
	) noexcept = 0;
	virtual void SetFeatureStatus(
		eEngineFeatureSDK id, bool status
	) noexcept = 0;
	virtual void SetFeatureStatus(
		eEngineFeatureWindow id, bool status
	) noexcept = 0;

	virtual void SetFeatureStatus(
		eEngineSupportedRenderer version, bool status
	) noexcept = 0;

	virtual void SetFeatureStatus(
		eEngineFeatureRendererVendor vendor, bool status
	) noexcept = 0;

	virtual void SetFeatureStatus(
		const ktk_vector<
			eEngineSupportedRenderer,
			KOTEK_DEF_FALLBACK_RENDERERS_VERSIONS_COUNT>&
			fallback_versions
	) noexcept = 0;
	virtual void
	SetFeatureStatus(const ktk_vector<
					 eEngineFeatureRenderer,
					 KOTEK_DEF_FALLBACK_RENDERERS_COUNT>& gapis
	) noexcept = 0;

	virtual eEngineFeature GetEngineFeature(void
	) const noexcept = 0;
	virtual eEngineFeatureRender GetEngineFeatureRender(void
	) const noexcept = 0;
	virtual eEngineFeatureRenderer GetEngineFeatureRenderer(void
	) const noexcept = 0;
	virtual eEngineFeatureRendererVendor
	GetEngineFeatureRendererVendor(void) const noexcept = 0;
	virtual eEngineFeatureSDK GetEngineFeatureSDK(void
	) const noexcept = 0;
	virtual eEngineFeatureWindow GetEngineFeatureWindow(void
	) const noexcept = 0;

	virtual eEngineSupportedRenderer GetRendererVersionEnum(void
	) const noexcept = 0;
	virtual ktk::enum_base_t GetRendererVersion(void
	) const noexcept = 0;
	virtual const ktk_vector<
		eEngineFeatureRenderer,
		KOTEK_DEF_FALLBACK_RENDERERS_COUNT>&
	GetFallbackRendereres(void) const noexcept = 0;
	virtual const ktk_vector<
		eEngineSupportedRenderer,
		KOTEK_DEF_FALLBACK_RENDERERS_VERSIONS_COUNT>&
	GetFallbackRendererVersions(void) const noexcept = 0;

	virtual ktk::cstring GetRenderName(void) const noexcept = 0;

	virtual ktk::size_t Get_VideoMemoryTotal(void
	) const noexcept = 0;
	virtual ktk::size_t Get_VideoMemoryForInitialize(void
	) const noexcept = 0;
	virtual void Set_VideoMemoryForInitialize(ktk::size_t value
	) noexcept = 0;

	virtual bool IsCurrentRenderLegacy(void) const noexcept = 0;
	virtual bool IsCurrentRenderModern(void) const noexcept = 0;
	virtual int GetARGC(void) const noexcept = 0;
	virtual char** GetARGV(void) const noexcept = 0;
	virtual void SetARGC(int) noexcept = 0;
	virtual void SetARGV(char**) noexcept = 0;
	virtual bool IsContainsConsoleCommandLineArgument(
		const ktk::cstring& your_argument
	) const noexcept = 0;

	/// @brief This method means
	/// that argument line of
	/// application contains
	/// valid request for
	/// creating renderer. It
	/// means that user can
	/// specify only one
	/// renderer and one version
	/// for that. For example
	/// this line will be
	/// invalid: --render_dx_9
	/// --render_vk1_3 or this
	/// line: --render_vk1_0
	/// --render_vk1_3 we can't
	/// understand what user
	/// wanted to say, so we
	/// support only this type
	/// of request when user
	/// pass only one line with
	/// --render_yourrednerername_version
	/// or
	/// --render_yourrenderernameversion_subversion
	/// @param void, passes
	/// nothing to this method
	/// @return if line is valid
	/// returns true otherwise
	/// is false
	virtual bool IsUserSpecifiedValidRenderer(void
	) const noexcept = 0;

	// TODO: add ANGLE
	virtual bool IsUserSpecifiedRendererOpenGLInCommandLine(void
	) const noexcept = 0;
	virtual bool
	IsUserSpecifiedRendererDirectXInCommandLine(void
	) const noexcept = 0;
	virtual bool IsUserSpecifiedRendererVulkanInCommandLine(void
	) const noexcept = 0;

	virtual eEngineSupportedRenderer
	GetRendererVersionFromCommandLine(void) const noexcept = 0;

	// TODO: add for angle here

	virtual bool IsApplicationWorking(void) const noexcept = 0;
	virtual void SetApplicationWorking(bool status
	) noexcept = 0;

	/// @brief \~english value of --kotek_frames=N: exit the main loop after N
	/// frames (smoke testing / CI); 0 means unlimited
	virtual kun_ktk uint32_t Get_FramesLimit(void) const noexcept = 0;

	/// @brief \~english true when --kotek_plugins_template was passed: the
	/// engine writes plugins/plugins.template.json (every known module with
	/// an empty dll field) and exits with code 0 (plugin override system,
	/// task K21)
	virtual bool Is_PluginsTemplateRequested(void) const noexcept = 0;

	/// @brief \~english true when --kotek_plugins_modules was passed: the
	/// engine writes plugins/plugins.modules.json (plain array of the known
	/// module names) and exits with code 0 (plugin override system, task
	/// K21)
	virtual bool Is_PluginsModulesRequested(void) const noexcept = 0;

	/// @brief \~english true when --kotek_help was passed: the engine prints
	/// every supported command line flag with its meaning and exits with
	/// code 0 (task K23)
	virtual bool Is_HelpRequested(void) const noexcept = 0;

	/// @brief \~english true when --log_file=<path> was passed: the engine
	/// log output goes to the given file instead of the default (task K23)
	virtual bool Is_LogFileSpecified(void) const noexcept = 0;

	/// @brief \~english value of --log_file=<path> (empty when unspecified)
	virtual const char* Get_LogFile(void) const noexcept = 0;

	/// @brief \~english --log_level: 0=trace, 1=debug, 2=info (default),
	/// 3=warning, 4=error, 5=off
	virtual kun_ktk uint8_t Get_LogLevel(void) const noexcept = 0;
	virtual bool Is_LogConsoleEnabled(void) const noexcept = 0;
	virtual bool Is_LogFileEnabled(void) const noexcept = 0;
	virtual bool Is_LogDebugEnabled(void) const noexcept = 0;

	/// @brief \~english number of queued --exec="<cmd>" console commands
	/// (task K23); commands execute in order after console registration
	virtual kun_ktk uint8_t Get_ExecCommandCount(void) const noexcept = 0;

	/// @brief \~english the i-th queued --exec command (index <
	/// Get_ExecCommandCount, otherwise an empty string)
	virtual const char* Get_ExecCommand(kun_ktk uint8_t index
	) const noexcept = 0;

	/// @brief \~english true when --fullscreen was passed (and --windowed
	/// was not): the main window starts fullscreen (task K23)
	virtual bool Is_FullscreenMode(void) const noexcept = 0;

	/// @brief \~english vsync state from flags (task K23): true = enabled
	/// (--vsync or default, also wins a conflicting --novsync)
	virtual bool Is_VSyncEnabled(void) const noexcept = 0;

	/// @brief \~english true when --headless was passed: the main window
	/// starts hidden while rendering and logic keep running (task K23)
	virtual bool Is_Headless(void) const noexcept = 0;

	/// @brief \~english zero-based --monitor index; 0 is the primary monitor
	virtual kun_ktk uint8_t Get_MonitorIndex(void) const noexcept = 0;

	/// @brief \~english --width/--height in pixels; 0 selects the monitor's
	/// native extent for that axis
	virtual kun_ktk uint16_t Get_WindowWidth(void) const noexcept = 0;
	virtual kun_ktk uint16_t Get_WindowHeight(void) const noexcept = 0;

	/// @brief \~english --seed=N and --fixed_step=seconds (0 = real frame
	/// time). These are deterministic inputs owned by the framework config;
	/// the layer's frame loop consumes them instead of reparsing argv.
	virtual bool Is_SeedSpecified(void) const noexcept = 0;
	virtual kun_ktk uint32_t Get_Seed(void) const noexcept = 0;
	virtual float Get_FixedTimeStep(void) const noexcept = 0;

	/// @brief \~english repeatable --debug=<group>; "all" enables every
	/// group and "none" clears groups parsed so far. Names are user-extensible.
	virtual bool Is_DebugGroupEnabled(const char* p_group
	) const noexcept = 0;

	virtual void
	Set_UserLibrary(const ktk_filesystem_path& path_to_library
	) noexcept = 0;
	virtual void* Get_UserLibrary(void) noexcept = 0;

	virtual void Set_UserLibrary_Name(
		const ktk_cstring<
			KOTEK_DEF_USER_ENGINE_LIBRARY_NAME_LENGTH>& name
	) = 0;

	virtual const char* Get_UserLibrary_Name(void
	) const noexcept = 0;

	virtual void Set_FS_PriorityList(const kun_ktk uint8_t (&arr
	)[static_cast<kun_ktk uint8_t>(
		eFileSystemPriorityType::kEndOfEnum
	)]) = 0;

	virtual const kun_ktk uint8_t* Get_FS_PriorityList(void
	) const noexcept = 0;
	virtual kun_ktk uint8_t Get_FS_PriorityListSize(void
	) const noexcept = 0;
	virtual void Set_FS_FeaturesFlag(kun_ktk uint16_t features
	) = 0;
	virtual kun_ktk uint16_t Get_FS_FeaturesFlag(void
	) const noexcept = 0;
	virtual void Set_UserLibrary_CallbackName(
		eUserEngineLibraryCallbacks callback_id,
		const ktk_cstring<
			KOTEK_DEF_USER_ENGINE_LIBRARY_CALLBACK_NAME_LENGTH>&
			name
	) = 0;
	virtual const char* Get_UserLibrary_CallbackName(
		eUserEngineLibraryCallbacks callback_id
	) const noexcept = 0;
};

class ktkIComponentAllocator
{
public:
	virtual ~ktkIComponentAllocator() {}

	virtual bool Create(ktk::uint32_t id) noexcept = 0;
	virtual void* Get(ktk::uint32_t id) noexcept = 0;
	virtual bool Remove(ktk::uint32_t id) noexcept = 0;
	virtual ktk::cstring GetDebugName(void) const noexcept = 0;
	virtual ktk::ustring GetComponentName(void
	) const noexcept = 0;
	virtual void DrawImGui(
		KUN_KOTEK KUN_CORE ktkMainManager* main_manager,
		ktk::uint32_t entity_id
	) noexcept = 0;
};

class ktkIWindow
{
public:
	virtual ~ktkIWindow(void) {}

	virtual int GetWidth(void) const noexcept = 0;
	virtual int GetHeight(void) const noexcept = 0;

	// TODO: be sure that if we
	// don't use any window
	// library we need to
	// implement own and in such
	// case we should return
	// native HWND, linux
	// window's handle and etc
	/// @brief it depends. If
	/// you use GLFW =
	/// glfwWindow, SDL = sdl's
	/// window handle and etc
	/// @param
	/// @return
	virtual void* GetHandle(void) const noexcept = 0;
	virtual void* Get_OSData(void) noexcept = 0;
	virtual void Initialize(
		kun_core eEngineSupportedRenderer version,
		kun_core eEngineFeatureRendererVendor vendor
	) = 0;
	virtual void Shutdown(void) = 0;
	virtual void PollEvents(void) = 0;
	virtual bool Is_NeedToClose(void) = 0;
	virtual void MakeContextCurrent(void) noexcept = 0;
	virtual void SetStringToTitle(
		ktk::enum_base_t id, const char* p_utf8_or_char_string
	) noexcept = 0;
	virtual void RemoveStringFromTitle(ktk::enum_base_t id
	) noexcept = 0;
	virtual ktk::cstring GetTitle(void) const noexcept = 0;

	virtual void Set_InputType(ktk::enum_base_t type
	) noexcept = 0;

	virtual void HideWindow(void) noexcept = 0;

	/// @brief \~english switch the window between fullscreen (on the primary
	/// monitor) and windowed mode (task K23, --fullscreen/--windowed)
	virtual void Set_Fullscreen(bool status) noexcept = 0;
	virtual void RegisterUserMainManager(
		ktkMainManager* p_manager
	) noexcept = 0;
};

/// @brief \~english GUI console window over the OS window (log output,
/// command input); default implementation is ktkWindowConsole in
/// kotek.core.window, registered into ktkMainManager at module init
class ktkIWindowConsole
{
public:
	virtual ~ktkIWindowConsole(void) {}

	/// @brief window in order to obtain parent's window handle, resource
	/// manager for creating file for reading (log file)
	virtual void Initialize(
		ktkIWindow* p_window,
		ktkIFileSystem* p_manager,
		ktkIInput* p_input,
		ktkILogger* p_logger,
		ktkIConsole* p_console,
		int imgui_mainmenubar_height,
		const ktk_filesystem_path& full_path_to_log_file
	) = 0;
	virtual void Shutdown(void) = 0;
	virtual void Update(void) = 0;

	virtual void Show(void) = 0;
	virtual void Hide(void) = 0;
};

class ktkIWindowManager
{
public:
	virtual ~ktkIWindowManager(void) {}

	virtual void Initialize() = 0;
	virtual void Shutdown(void) = 0;

	virtual void ActiveWindow_PollEvents(void) = 0;
	virtual void* ActiveWindow_GetHandle(void
	) const noexcept = 0;
	virtual int ActiveWindow_GetHeight(void) const noexcept = 0;
	virtual int ActiveWindow_GetWidth(void) const noexcept = 0;
	virtual bool ActiveWindow_ShouldToClose(void) = 0;
	virtual void ActiveWindow_MakeContextCurrent(void
	) noexcept = 0;

	virtual ktkIWindow* Get_ActiveWindow(void
	) const noexcept = 0;
	virtual void Set_ActiveWindow(ktkIWindow* p_window
	) noexcept = 0;
};

class ktkIGameUIManager
{
public:
	virtual ~ktkIGameUIManager(void) {}

	virtual void Initialize(
		ktkIFrameworkConfig* p_config,
		void* p_os_window_handle,
		int width,
		int height
	) noexcept = 0;

	virtual void Render(void) noexcept = 0;
	virtual void Update(void) noexcept = 0;
	virtual void Shutdown(void) noexcept = 0;
	virtual bool LoadDocument(const char* p_path_to_file) = 0;
};

class ktkILogManager
{
public:
	virtual ~ktkILogManager(void) {}

	virtual void Initialize(void) noexcept = 0;
	virtual void Shutdown(void) noexcept = 0;

	virtual void AddText(const ktk::ustring& message
	) noexcept = 0;
};

class ktkIVideoPlayerManager
{
public:
	virtual ~ktkIVideoPlayerManager(void) {}

	virtual void Initialize(void) noexcept = 0;
	virtual void Shutdown(void) noexcept = 0;
	virtual void Render(void) noexcept = 0;
};

/// \~russian @brief данный
/// класс создан чтобы
/// @brief \~english Multithreaded-imgui context manager interface.
///
/// Dear ImGui supports multiple ImGuiContext objects, but the
/// current-context pointer (GImGui) is a plain global, not thread-local.
/// Two threads must therefore never interleave ImGui calls on different
/// contexts without external serialization. This manager implements the
/// only two safe models:
///   1. default single-UI-thread model (one context, no locking needed)
///   2. context-per-thread + serialization: each thread that wants UI gets
///      its own context (CreateContextForThread + BindThreadContext) and
///      brackets every ImGui section with Lock()/Unlock() (or the RAII
///      guard in kotek_ui_imgui_context_manager.h), which serializes access
///      and binds the caller's own context before any ImGui call.
/// In debug builds the implementation asserts that a thread only touches
/// the context bound to it.
class ktkIImguiContextManager
{
public:
	virtual ~ktkIImguiContextManager(void) {}

	/// @brief \~english creates and owns a new named imgui context (call
	/// once per UI-producing thread, from any thread)
	virtual bool CreateContextForThread(const char* p_name) = 0;

	/// @brief \~english binds a previously created named context to the
	/// CALLING thread (call once at that thread's start)
	virtual bool BindThreadContext(const char* p_name) = 0;

	/// @brief \~english unbinds the calling thread (optional at thread end)
	virtual void UnbindThreadContext(void) = 0;

	/// @brief \~english context bound to the calling thread, or the default
	/// context when unbound (single-threaded model)
	virtual ImGuiContext* Get_ThreadContext(void) = 0;

	/// @brief \~english adopts an externally created context as the default
	/// one (e.g. the context the render pass created first)
	virtual void AdoptDefaultContext(ImGuiContext* p_context) = 0;

	/// @brief \~english serializes imgui access and SetCurrentContext to the
	/// calling thread's bound context; pair every Lock with Unlock
	virtual void Lock(void) = 0;
	virtual void Unlock(void) = 0;

	/// @brief \~english destroys every owned context (adopted default is NOT
	/// destroyed — ownership stays with its creator)
	virtual void Shutdown(void) = 0;
};

/// пользователь и разработчик
/// могли определять текущий
/// wrapper для imgui
/// библиотеки. Их всего две это
/// ImGui и Nuklear. Сделано это
/// с одной целью, чтобы
/// пользователь мог иметь
/// возможность создания окна в
/// exe, но определять логику
/// оконной библиотеки в dll.
class ktkIImguiWrapper
{
public:
	virtual ~ktkIImguiWrapper(void) {}

	/// @brief \~english multithreaded-imgui context manager owned by this
	/// wrapper (see ktkIImguiContextManager docs for the two safe models)
	virtual ktkIImguiContextManager* Get_ContextManager(void) = 0;


	// the windowing backend is hidden behind void* native handles (task
	// K17 phase 2/e): the active backend (GLFW by default, kotek's own
	// Win32 backend under KOTEK_WINDOW_LIBRARY=WIN32) interprets the
	// handle — consumers pass GetWindowHandle() either way
	virtual bool ImGui_InitForOpenGL(
		void* p_native_window, bool install_callbacks) = 0;
	virtual bool ImGui_InitForVulkan(
		void* p_native_window, bool install_callbacks) = 0;
	virtual bool ImGui_InitForOther(
		void* p_native_window, bool install_callbacks) = 0;
	virtual void ImGui_ShutdownPlatform() = 0;
	virtual void ImGui_NewFramePlatform() = 0;

	virtual void ImGui_WindowFocusCallback(
		void* p_native_window, int focused) = 0;
	virtual void ImGui_CursorEnterCallback(
		void* p_native_window, int entered) = 0;
	virtual void ImGui_MouseButtonCallback(
		void* p_native_window, int button, int action, int mods) = 0;
	virtual void ImGui_ScrollCallback(
		void* p_native_window, double xoffset, double yoffset) = 0;
	virtual void ImGui_KeyCallback(
		void* p_native_window, int key, int scancode, int action,
		int mods) = 0;
	virtual void ImGui_CharCallback(
		void* p_native_window, unsigned int c) = 0;
	virtual void ImGui_MonitorCallback(
		void* p_native_monitor, int event) = 0;
	virtual void ImGui_CursorPosCallback(
		void* p_native_window, double x, double y) = 0;

	virtual bool
	ImGui_ImplOpenGL3_Init(const char* glsl_version = NULL) = 0;
	virtual void ImGui_ImplOpenGL3_Shutdown() = 0;
	virtual void ImGui_ImplOpenGL3_NewFrame() = 0;
	virtual void
	ImGui_ImplOpenGL3_RenderDrawData(ImDrawData* draw_data) = 0;

	virtual bool ImGui_ImplOpenGL3_CreateFontsTexture() = 0;
	virtual void ImGui_ImplOpenGL3_DestroyFontsTexture() = 0;
	virtual bool ImGui_ImplOpenGL3_CreateDeviceObjects() = 0;
	virtual void ImGui_ImplOpenGL3_DestroyDeviceObjects() = 0;

	virtual void ImGui_ImplVulkan_Shutdown() = 0;

	/// @brief \~english constructs a default ImFontConfig inside the imgui
	/// implementation (the ImFontConfig ctor is a library symbol, callers
	/// must not invoke it directly across module boundaries)
	virtual ImFontConfig ImFontConfig_Create(void) = 0;

	/// @brief \~english ImFontAtlas member functions routed through the
	/// interface (atlas pointer is obtained from GetIO().Fonts)
	virtual ImFont* FontAtlas_AddFontFromMemoryTTF(
		ImFontAtlas* p_atlas,
		void* p_font_data,
		int font_data_size,
		float size_pixels,
		const ImFontConfig* p_font_cfg = NULL,
		const ImWchar* p_glyph_ranges = NULL
	) = 0;
	virtual const ImWchar* FontAtlas_GetGlyphRangesCyrillic(
		ImFontAtlas* p_atlas
	) = 0;
	virtual void FontAtlas_GetTexDataAsRGBA32(
		ImFontAtlas* p_atlas,
		unsigned char** pp_out_pixels,
		int* p_out_width,
		int* p_out_height,
		int* p_out_bytes_per_pixel = NULL
	) = 0;
	virtual void FontAtlas_SetTexID(
		ImFontAtlas* p_atlas, ImTextureID tex_id
	) = 0;

	virtual void*
	CreateContext(void* shared_font_atlas = NULL) = 0;
	virtual void DestroyContext(void* ctx = NULL) = 0;
	virtual ImGuiContext* GetCurrentContext() = 0;
	virtual void SetCurrentContext(ImGuiContext* ctx) = 0;
	virtual ImGuiIO& GetIO() = 0;
	virtual ImGuiStyle& GetStyle() = 0;
	virtual void NewFrame() = 0;
	virtual void EndFrame() = 0;
	virtual void Render() = 0;
	virtual ImDrawData* GetDrawData() = 0;

	virtual void ShowDemoWindow(bool* p_open = NULL) = 0;
	virtual void ShowMetricsWindow(bool* p_open = NULL) = 0;
	virtual void ShowStackToolWindow(bool* p_open = NULL) = 0;
	virtual void ShowAboutWindow(bool* p_open = NULL) = 0;
	virtual void ShowStyleEditor(ImGuiStyle* ref = NULL) = 0;
	virtual bool ShowStyleSelector(const char* label) = 0;
	virtual void ShowFontSelector(const char* label) = 0;
	virtual void ShowUserGuide() = 0;
	virtual const char* GetVersion() = 0;
	virtual void StyleColorsDark(void* dst = NULL) = 0;
	virtual void StyleColorsLight(ImGuiStyle* dst = NULL) = 0;
	virtual void StyleColorsClassic(ImGuiStyle* dst = NULL) = 0;

	virtual bool Begin(
		const char* name,
		bool* p_open = NULL,
		ImGuiWindowFlags flags = 0
	) = 0;
	virtual void End() = 0;

	virtual bool BeginChild(
		const char* str_id,
		const ImVec2& size = ImVec2(0, 0),
		bool border = false,
		ImGuiWindowFlags flags = 0
	) = 0;
	virtual bool BeginChild(
		ImGuiID id,
		const ImVec2& size = ImVec2(0, 0),
		bool border = false,
		ImGuiWindowFlags flags = 0
	) = 0;
	virtual void EndChild() = 0;

	virtual bool IsWindowAppearing() = 0;
	virtual bool IsWindowCollapsed() = 0;
	virtual bool
	IsWindowFocused(ImGuiFocusedFlags flags = 0) = 0;
	virtual bool
	IsWindowHovered(ImGuiHoveredFlags flags = 0) = 0;

	virtual ImDrawList* GetWindowDrawList() = 0;
	virtual ImVec2 GetWindowPos() = 0;
	virtual ImVec2 GetWindowSize() = 0;
	virtual float GetWindowWidth() = 0;
	virtual float GetWindowHeight() = 0;

	virtual void SetNextWindowPos(
		const ImVec2& pos,
		ImGuiCond cond = 0,
		const ImVec2& pivot = ImVec2(0, 0)
	) = 0;
	virtual void SetNextWindowSize(
		const ImVec2& size, ImGuiCond cond = 0
	) = 0;
	virtual void SetNextWindowSizeConstraints(
		const ImVec2& size_min,
		const ImVec2& size_max,
		ImGuiSizeCallback custom_callback = NULL,
		void* custom_callback_data = NULL
	) = 0;
	virtual void SetNextWindowContentSize(const ImVec2& size
	) = 0;
	virtual void SetNextWindowCollapsed(
		bool collapsed, ImGuiCond cond = 0
	) = 0;
	virtual void SetNextWindowFocus() = 0;
	virtual void SetNextWindowBgAlpha(float alpha) = 0;
	virtual void SetNextWindowViewport(ImGuiID viewport_id) = 0;
	virtual void
	SetWindowPos(const ImVec2& pos, ImGuiCond cond = 0) = 0;
	virtual void
	SetWindowSize(const ImVec2& size, ImGuiCond cond = 0) = 0;
	virtual void
	SetWindowCollapsed(bool collapsed, ImGuiCond cond = 0) = 0;
	virtual void SetWindowFocus() = 0;
	virtual void SetWindowFontScale(float scale) = 0;
	virtual void SetWindowPos(
		const char* name, const ImVec2& pos, ImGuiCond cond = 0
	) = 0;
	virtual void SetWindowSize(
		const char* name, const ImVec2& size, ImGuiCond cond = 0
	) = 0;
	virtual void SetWindowCollapsed(
		const char* name, bool collapsed, ImGuiCond cond = 0
	) = 0;
	virtual void SetWindowFocus(const char* name) = 0;

	virtual float GetScrollX() = 0;
	virtual float GetScrollY() = 0;
	virtual void SetScrollX(float scroll_x) = 0;
	virtual void SetScrollY(float scroll_y) = 0;
	virtual float GetScrollMaxX() = 0;
	virtual float GetScrollMaxY() = 0;
	virtual void
	SetScrollHereX(float center_x_ratio = 0.5f) = 0;
	virtual void
	SetScrollHereY(float center_y_ratio = 0.5f) = 0;
	virtual void SetScrollFromPosX(
		float local_x, float center_x_ratio = 0.5f
	) = 0;
	virtual void SetScrollFromPosY(
		float local_y, float center_y_ratio = 0.5f
	) = 0;

	virtual void PushFont(ImFont* font) = 0;
	virtual void PopFont() = 0;
	virtual void PushStyleColor(ImGuiCol idx, ImU32 col) = 0;
	virtual void
	PushStyleColor(ImGuiCol idx, const ImVec4& col) = 0;
	virtual void PopStyleColor(int count = 1) = 0;
	virtual void PushStyleVar(ImGuiStyleVar idx, float val) = 0;
	virtual void
	PushStyleVar(ImGuiStyleVar idx, const ImVec2& val) = 0;
	virtual void PopStyleVar(int count = 1) = 0;
	virtual void
	PushAllowKeyboardFocus(bool allow_keyboard_focus) = 0;
	virtual void PopAllowKeyboardFocus() = 0;
	virtual void PushButtonRepeat(bool repeat) = 0;
	virtual void PopButtonRepeat() = 0;

	virtual void PushItemWidth(float item_width) = 0;
	virtual void PopItemWidth() = 0;
	virtual void SetNextItemWidth(float item_width) = 0;
	virtual float CalcItemWidth() = 0;
	virtual void
	PushTextWrapPos(float wrap_local_pos_x = 0.0f) = 0;
	virtual void PopTextWrapPos() = 0;

	virtual ImFont* GetFont() = 0;
	virtual float GetFontSize() = 0;
	virtual ImVec2 GetFontTexUvWhitePixel() = 0;
	virtual ImU32
	GetColorU32(ImGuiCol idx, float alpha_mul = 1.0f) = 0;
	virtual ImU32 GetColorU32(const ImVec4& col) = 0;
	virtual ImU32 GetColorU32(ImU32 col) = 0;
	virtual const ImVec4& GetStyleColorVec4(ImGuiCol idx) = 0;

	virtual void Separator() = 0;
	virtual void SeparatorText(const char* p_text) = 0;
	virtual void SameLine(
		float offset_from_start_x = 0.0f, float spacing = -1.0f
	) = 0;
	virtual void NewLine() = 0;
	virtual void Spacing() = 0;
	virtual void Dummy(const ImVec2& size) = 0;
	virtual void Indent(float indent_w = 0.0f) = 0;
	virtual void Unindent(float indent_w = 0.0f) = 0;
	virtual void BeginGroup() = 0;
	virtual void EndGroup() = 0;
	virtual ImVec2 GetCursorPos() = 0;
	virtual float GetCursorPosX() = 0;
	virtual float GetCursorPosY() = 0;
	virtual void SetCursorPos(const ImVec2& local_pos) = 0;
	virtual void SetCursorPosX(float local_x) = 0;
	virtual void SetCursorPosY(float local_y) = 0;
	virtual ImVec2 GetCursorStartPos() = 0;
	virtual ImVec2 GetCursorScreenPos() = 0;
	virtual void SetCursorScreenPos(const ImVec2& pos) = 0;
	virtual void AlignTextToFramePadding() = 0;
	virtual float GetTextLineHeight() = 0;
	virtual float GetTextLineHeightWithSpacing() = 0;
	virtual float GetFrameHeight() = 0;
	virtual float GetFrameHeightWithSpacing() = 0;

	virtual void PushID(const char* str_id) = 0;
	virtual void PushID(
		const char* str_id_begin, const char* str_id_end
	) = 0;
	virtual void PushID(const void* ptr_id) = 0;
	virtual void PushID(int int_id) = 0;
	virtual void PopID() = 0;
	virtual ImGuiID GetID(const char* str_id) = 0;
	virtual ImGuiID
	GetID(const char* str_id_begin, const char* str_id_end) = 0;
	virtual ImGuiID GetID(const void* ptr_id) = 0;

	virtual void TextUnformatted(
		const char* text, const char* text_end = NULL
	) = 0;
	virtual void Text(const char* fmt, ...) = 0;
	virtual void TextV(const char* fmt, va_list args) = 0;
	virtual void
	TextColored(const ImVec4& col, const char* fmt, ...) = 0;
	virtual void TextColoredV(
		const ImVec4& col, const char* fmt, va_list args
	) = 0;
	virtual void TextDisabled(const char* fmt, ...) = 0;
	virtual void
	TextDisabledV(const char* fmt, va_list args) = 0;
	virtual void TextWrapped(const char* fmt, ...) = 0;
	virtual void
	TextWrappedV(const char* fmt, va_list args) = 0;
	virtual void
	LabelText(const char* label, const char* fmt, ...) = 0;
	virtual void LabelTextV(
		const char* label, const char* fmt, va_list args
	) = 0;
	virtual void BulletText(const char* fmt, ...) = 0;
	virtual void BulletTextV(const char* fmt, va_list args) = 0;

	virtual bool Button(
		const char* label, const ImVec2& size = ImVec2(0, 0)
	) = 0;
	virtual bool SmallButton(const char* label) = 0;
	virtual bool InvisibleButton(
		const char* str_id,
		const ImVec2& size,
		ImGuiButtonFlags flags = 0
	) = 0;
	virtual bool
	ArrowButton(const char* str_id, ImGuiDir dir) = 0;
	virtual void Image(
		ImTextureID user_texture_id,
		const ImVec2& size,
		const ImVec2& uv0 = ImVec2(0, 0),
		const ImVec2& uv1 = ImVec2(1, 1),
		const ImVec4& tint_col = ImVec4(1, 1, 1, 1),
		const ImVec4& border_col = ImVec4(0, 0, 0, 0)
	) = 0;
	virtual bool ImageButton(
		const char* str_id,
		ImTextureID user_texture_id,
		const ImVec2& image_size,
		const ImVec2& uv0 = ImVec2(0, 0),
		const ImVec2& uv1 = ImVec2(1, 1),
		const ImVec4& bg_col = ImVec4(0, 0, 0, 0),
		const ImVec4& tint_col = ImVec4(1, 1, 1, 1)
	) = 0; // <0 frame_
	virtual bool Checkbox(const char* label, bool* v) = 0;
	virtual bool CheckboxFlags(
		const char* label, int* flags, int flags_value
	) = 0;
	virtual bool CheckboxFlags(
		const char* label,
		unsigned int* flags,
		unsigned int flags_value
	) = 0;
	virtual bool
	RadioButton(const char* label, bool active) = 0;
	virtual bool
	RadioButton(const char* label, int* v, int v_button) = 0;
	virtual void ProgressBar(
		float fraction,
		const ImVec2& size_arg = ImVec2(-FLT_MIN, 0),
		const char* overlay = NULL
	) = 0;
	virtual void Bullet() = 0;

	virtual bool BeginCombo(
		const char* label,
		const char* preview_value,
		ImGuiComboFlags flags = 0
	) = 0;
	virtual void EndCombo() = 0;
	virtual bool Combo(
		const char* label,
		int* current_item,
		const char* const items[],
		int items_count,
		int popup_max_height_in_items = -1
	) = 0;
	virtual bool Combo(
		const char* label,
		int* current_item,
		const char* items_separated_by_zeros,
		int popup_max_height_in_items = -1
	) = 0;
	virtual bool Combo(
		const char* label,
		int* current_item,
		bool (*items_getter)(
			void* data, int idx, const char** out_text
		),
		void* data,
		int items_count,
		int popup_max_height_in_items = -1
	) = 0;
	virtual bool DragFloat(
		const char* label,
		float* v,
		float v_speed = 1.0f,
		float v_min = 0.0f,
		float v_max = 0.0f,
		const char* format = "%.3f",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragFloat2(
		const char* label,
		float v[2],
		float v_speed = 1.0f,
		float v_min = 0.0f,
		float v_max = 0.0f,
		const char* format = "%.3f",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragFloat3(
		const char* label,
		float v[3],
		float v_speed = 1.0f,
		float v_min = 0.0f,
		float v_max = 0.0f,
		const char* format = "%.3f",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragFloat4(
		const char* label,
		float v[4],
		float v_speed = 1.0f,
		float v_min = 0.0f,
		float v_max = 0.0f,
		const char* format = "%.3f",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragFloatRange2(
		const char* label,
		float* v_current_min,
		float* v_current_max,
		float v_speed = 1.0f,
		float v_min = 0.0f,
		float v_max = 0.0f,
		const char* format = "%.3f",
		const char* format_max = NULL,
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragInt(
		const char* label,
		int* v,
		float v_speed = 1.0f,
		int v_min = 0,
		int v_max = 0,
		const char* format = "%d",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragInt2(
		const char* label,
		int v[2],
		float v_speed = 1.0f,
		int v_min = 0,
		int v_max = 0,
		const char* format = "%d",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragInt3(
		const char* label,
		int v[3],
		float v_speed = 1.0f,
		int v_min = 0,
		int v_max = 0,
		const char* format = "%d",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragInt4(
		const char* label,
		int v[4],
		float v_speed = 1.0f,
		int v_min = 0,
		int v_max = 0,
		const char* format = "%d",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragIntRange2(
		const char* label,
		int* v_current_min,
		int* v_current_max,
		float v_speed = 1.0f,
		int v_min = 0,
		int v_max = 0,
		const char* format = "%d",
		const char* format_max = NULL,
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragScalar(
		const char* label,
		ImGuiDataType data_type,
		void* p_data,
		float v_speed = 1.0f,
		const void* p_min = NULL,
		const void* p_max = NULL,
		const char* format = NULL,
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool DragScalarN(
		const char* label,
		ImGuiDataType data_type,
		void* p_data,
		int components,
		float v_speed = 1.0f,
		const void* p_min = NULL,
		const void* p_max = NULL,
		const char* format = NULL,
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderFloat(
		const char* label,
		float* v,
		float v_min,
		float v_max,
		const char* format = "%.3f",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderFloat2(
		const char* label,
		float v[2],
		float v_min,
		float v_max,
		const char* format = "%.3f",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderFloat3(
		const char* label,
		float v[3],
		float v_min,
		float v_max,
		const char* format = "%.3f",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderFloat4(
		const char* label,
		float v[4],
		float v_min,
		float v_max,
		const char* format = "%.3f",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderAngle(
		const char* label,
		float* v_rad,
		float v_degrees_min = -360.0f,
		float v_degrees_max = +360.0f,
		const char* format = "%.0f deg",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderInt(
		const char* label,
		int* v,
		int v_min,
		int v_max,
		const char* format = "%d",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderInt2(
		const char* label,
		int v[2],
		int v_min,
		int v_max,
		const char* format = "%d",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderInt3(
		const char* label,
		int v[3],
		int v_min,
		int v_max,
		const char* format = "%d",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderInt4(
		const char* label,
		int v[4],
		int v_min,
		int v_max,
		const char* format = "%d",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderScalar(
		const char* label,
		ImGuiDataType data_type,
		void* p_data,
		const void* p_min,
		const void* p_max,
		const char* format = NULL,
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool SliderScalarN(
		const char* label,
		ImGuiDataType data_type,
		void* p_data,
		int components,
		const void* p_min,
		const void* p_max,
		const char* format = NULL,
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool VSliderFloat(
		const char* label,
		const ImVec2& size,
		float* v,
		float v_min,
		float v_max,
		const char* format = "%.3f",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool VSliderInt(
		const char* label,
		const ImVec2& size,
		int* v,
		int v_min,
		int v_max,
		const char* format = "%d",
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool VSliderScalar(
		const char* label,
		const ImVec2& size,
		ImGuiDataType data_type,
		void* p_data,
		const void* p_min,
		const void* p_max,
		const char* format = NULL,
		ImGuiSliderFlags flags = 0
	) = 0;
	virtual bool InputText(
		const char* label,
		char* buf,
		size_t buf_size,
		ImGuiInputTextFlags flags = 0,
		ImGuiInputTextCallback callback = NULL,
		void* user_data = NULL
	) = 0;
	virtual bool InputTextMultiline(
		const char* label,
		char* buf,
		size_t buf_size,
		const ImVec2& size = ImVec2(0, 0),
		ImGuiInputTextFlags flags = 0,
		ImGuiInputTextCallback callback = NULL,
		void* user_data = NULL
	) = 0;
	virtual bool InputTextWithHint(
		const char* label,
		const char* hint,
		char* buf,
		size_t buf_size,
		ImGuiInputTextFlags flags = 0,
		ImGuiInputTextCallback callback = NULL,
		void* user_data = NULL
	) = 0;
	virtual bool InputFloat(
		const char* label,
		float* v,
		float step = 0.0f,
		float step_fast = 0.0f,
		const char* format = "%.3f",
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool InputFloat2(
		const char* label,
		float v[2],
		const char* format = "%.3f",
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool InputFloat3(
		const char* label,
		float v[3],
		const char* format = "%.3f",
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool InputFloat4(
		const char* label,
		float v[4],
		const char* format = "%.3f",
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool InputInt(
		const char* label,
		int* v,
		int step = 1,
		int step_fast = 100,
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool InputInt2(
		const char* label,
		int v[2],
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool InputInt3(
		const char* label,
		int v[3],
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool InputInt4(
		const char* label,
		int v[4],
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool InputDouble(
		const char* label,
		double* v,
		double step = 0.0,
		double step_fast = 0.0,
		const char* format = "%.6f",
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool InputScalar(
		const char* label,
		ImGuiDataType data_type,
		void* p_data,
		const void* p_step = NULL,
		const void* p_step_fast = NULL,
		const char* format = NULL,
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool InputScalarN(
		const char* label,
		ImGuiDataType data_type,
		void* p_data,
		int components,
		const void* p_step = NULL,
		const void* p_step_fast = NULL,
		const char* format = NULL,
		ImGuiInputTextFlags flags = 0
	) = 0;
	virtual bool ColorEdit3(
		const char* label,
		float col[3],
		ImGuiColorEditFlags flags = 0
	) = 0;
	virtual bool ColorEdit4(
		const char* label,
		float col[4],
		ImGuiColorEditFlags flags = 0
	) = 0;
	virtual bool ColorPicker3(
		const char* label,
		float col[3],
		ImGuiColorEditFlags flags = 0
	) = 0;
	virtual bool ColorPicker4(
		const char* label,
		float col[4],
		ImGuiColorEditFlags flags = 0,
		const float* ref_col = NULL
	) = 0;
	virtual bool ColorButton(
		const char* desc_id,
		const ImVec4& col,
		ImGuiColorEditFlags flags = 0,
		ImVec2 size = ImVec2(0, 0)
	) = 0;
	virtual void SetColorEditOptions(ImGuiColorEditFlags flags
	) = 0;
	virtual bool TreeNode(const char* label) = 0;
	virtual bool
	TreeNode(const char* str_id, const char* fmt, ...) = 0;
	virtual bool
	TreeNode(const void* ptr_id, const char* fmt, ...) = 0;
	virtual bool TreeNodeV(
		const char* str_id, const char* fmt, va_list args
	) = 0;
	virtual bool TreeNodeV(
		const void* ptr_id, const char* fmt, va_list args
	) = 0;
	virtual bool TreeNodeEx(
		const char* label, ImGuiTreeNodeFlags flags = 0
	) = 0;
	virtual bool TreeNodeEx(
		const char* str_id,
		ImGuiTreeNodeFlags flags,
		const char* fmt,
		...
	) = 0;
	virtual bool TreeNodeEx(
		const void* ptr_id,
		ImGuiTreeNodeFlags flags,
		const char* fmt,
		...
	) = 0;
	virtual bool TreeNodeExV(
		const char* str_id,
		ImGuiTreeNodeFlags flags,
		const char* fmt,
		va_list args
	) = 0;
	virtual bool TreeNodeExV(
		const void* ptr_id,
		ImGuiTreeNodeFlags flags,
		const char* fmt,
		va_list args
	) = 0;
	virtual void TreePush(const char* str_id) = 0;
	virtual void TreePush(const void* ptr_id = NULL) = 0;
	virtual void TreePop() = 0;
	virtual float GetTreeNodeToLabelSpacing() = 0;
	virtual bool CollapsingHeader(
		const char* label, ImGuiTreeNodeFlags flags = 0
	) = 0;
	virtual bool CollapsingHeader(
		const char* label,
		bool* p_visible,
		ImGuiTreeNodeFlags flags = 0
	) = 0;
	virtual void
	SetNextItemOpen(bool is_open, ImGuiCond cond = 0) = 0;
	virtual bool Selectable(
		const char* label,
		bool selected = false,
		ImGuiSelectableFlags flags = 0,
		const ImVec2& size = ImVec2(0, 0)
	) = 0;
	virtual bool Selectable(
		const char* label,
		bool* p_selected,
		ImGuiSelectableFlags flags = 0,
		const ImVec2& size = ImVec2(0, 0)
	) = 0;
	virtual bool BeginListBox(
		const char* label, const ImVec2& size = ImVec2(0, 0)
	) = 0;
	virtual void EndListBox() = 0;
	virtual bool ListBox(
		const char* label,
		int* current_item,
		const char* const items[],
		int items_count,
		int height_in_items = -1
	) = 0;
	virtual bool ListBox(
		const char* label,
		int* current_item,
		bool (*items_getter)(
			void* data, int idx, const char** out_text
		),
		void* data,
		int items_count,
		int height_in_items = -1
	) = 0;
	virtual void PlotLines(
		const char* label,
		const float* values,
		int values_count,
		int values_offset = 0,
		const char* overlay_text = NULL,
		float scale_min = FLT_MAX,
		float scale_max = FLT_MAX,
		ImVec2 graph_size = ImVec2(0, 0),
		int stride = sizeof(float)
	) = 0;
	virtual void PlotLines(
		const char* label,
		float (*values_getter)(void* data, int idx),
		void* data,
		int values_count,
		int values_offset = 0,
		const char* overlay_text = NULL,
		float scale_min = FLT_MAX,
		float scale_max = FLT_MAX,
		ImVec2 graph_size = ImVec2(0, 0)
	) = 0;
	virtual void PlotHistogram(
		const char* label,
		const float* values,
		int values_count,
		int values_offset = 0,
		const char* overlay_text = NULL,
		float scale_min = FLT_MAX,
		float scale_max = FLT_MAX,
		ImVec2 graph_size = ImVec2(0, 0),
		int stride = sizeof(float)
	) = 0;
	virtual void PlotHistogram(
		const char* label,
		float (*values_getter)(void* data, int idx),
		void* data,
		int values_count,
		int values_offset = 0,
		const char* overlay_text = NULL,
		float scale_min = FLT_MAX,
		float scale_max = FLT_MAX,
		ImVec2 graph_size = ImVec2(0, 0)
	) = 0;
	virtual void Value(const char* prefix, bool b) = 0;
	virtual void Value(const char* prefix, int v) = 0;
	virtual void Value(const char* prefix, unsigned int v) = 0;
	virtual void Value(
		const char* prefix,
		float v,
		const char* float_format = NULL
	) = 0;

	virtual bool BeginMenuBar() = 0;
	virtual void EndMenuBar() = 0;
	virtual bool BeginMainMenuBar() = 0;
	virtual void EndMainMenuBar() = 0;
	virtual bool
	BeginMenu(const char* label, bool enabled = true) = 0;
	virtual void EndMenu() = 0;
	virtual bool MenuItem(
		const char* label,
		const char* shortcut = NULL,
		bool selected = false,
		bool enabled = true
	) = 0;
	virtual bool MenuItem(
		const char* label,
		const char* shortcut,
		bool* p_selected,
		bool enabled = true
	) = 0;

	virtual void BeginTooltip() = 0;
	virtual void EndTooltip() = 0;
	virtual void SetTooltip(const char* fmt, ...) = 0;
	virtual void SetTooltipV(const char* fmt, va_list args) = 0;

	virtual bool BeginPopup(
		const char* str_id, ImGuiWindowFlags flags = 0
	) = 0;
	virtual bool BeginPopupModal(
		const char* name,
		bool* p_open = NULL,
		ImGuiWindowFlags flags = 0
	) = 0;
	virtual void EndPopup() = 0;

	virtual void OpenPopup(
		const char* str_id, ImGuiPopupFlags popup_flags = 0
	) = 0;
	virtual void
	OpenPopup(ImGuiID id, ImGuiPopupFlags popup_flags = 0) = 0;
	virtual void OpenPopupOnItemClick(
		const char* str_id = NULL,
		ImGuiPopupFlags popup_flags = 1
	) = 0;
	virtual void CloseCurrentPopup() = 0;

	/// @brief \~english closes the TOPMOST open popup anywhere in the
	/// popup stack (a no-op when none is open). CloseCurrentPopup only
	/// works from INSIDE a BeginPopup scope (it indexes
	/// g.BeginPopupStack, which is empty between frames) — a semantic
	/// "dismiss the open modal/menu" call from OUTSIDE any window's
	/// Begin (e.g. a cancel arbiter's adapter in a pass's OnUpdate)
	/// would silently no-op; this entry is the scope-free variant
	/// (found by zircon's UI-press harness, task Z17: the ESC
	/// consumer's dismissal of the failed-add modal never fired)
	virtual void CloseTopmostPopup() = 0;

	virtual bool BeginPopupContextItem(
		const char* str_id = NULL,
		ImGuiPopupFlags popup_flags = 1
	) = 0;
	virtual bool BeginPopupContextWindow(
		const char* str_id = NULL,
		ImGuiPopupFlags popup_flags = 1
	) = 0;
	virtual bool BeginPopupContextVoid(
		const char* str_id = NULL,
		ImGuiPopupFlags popup_flags = 1
	) = 0;

	virtual bool IsPopupOpen(
		const char* str_id, ImGuiPopupFlags flags = 0
	) = 0;

	virtual bool BeginTable(
		const char* str_id,
		int column,
		ImGuiTableFlags flags = 0,
		const ImVec2& outer_size = ImVec2(0.0f, 0.0f),
		float inner_width = 0.0f
	) = 0;
	virtual void EndTable() = 0;
	virtual void TableNextRow(
		ImGuiTableRowFlags row_flags = 0,
		float min_row_height = 0.0f
	) = 0;
	virtual bool TableNextColumn() = 0;
	virtual bool TableSetColumnIndex(int column_n) = 0;

	virtual void TableSetupColumn(
		const char* label,
		ImGuiTableColumnFlags flags = 0,
		float init_width_or_weight = 0.0f,
		ImGuiID user_id = 0
	) = 0;
	virtual void TableSetupScrollFreeze(int cols, int rows) = 0;
	virtual void TableHeadersRow() = 0;
	virtual void TableHeader(const char* label) = 0;

	virtual ImGuiTableSortSpecs* TableGetSortSpecs() = 0;

	virtual int TableGetColumnCount() = 0;
	virtual int TableGetColumnIndex() = 0;
	virtual int TableGetRowIndex() = 0;
	virtual const char*
	TableGetColumnName(int column_n = -1) = 0;
	virtual ImGuiTableColumnFlags
	TableGetColumnFlags(int column_n = -1) = 0;
	virtual void
	TableSetColumnEnabled(int column_n, bool v) = 0;
	virtual void TableSetBgColor(
		ImGuiTableBgTarget target,
		ImU32 color,
		int column_n = -1
	) = 0;

	virtual void Columns(
		int count = 1, const char* id = NULL, bool border = true
	) = 0;
	virtual void NextColumn() = 0;
	virtual int GetColumnIndex() = 0;
	virtual float GetColumnWidth(int column_index = -1) = 0;
	virtual void
	SetColumnWidth(int column_index, float width) = 0;
	virtual float GetColumnOffset(int column_index = -1) = 0;
	virtual void
	SetColumnOffset(int column_index, float offset_x) = 0;
	virtual int GetColumnsCount() = 0;

	virtual bool BeginTabBar(
		const char* str_id, ImGuiTabBarFlags flags = 0
	) = 0;
	virtual void EndTabBar() = 0;
	virtual bool BeginTabItem(
		const char* label,
		bool* p_open = NULL,
		ImGuiTabItemFlags flags = 0
	) = 0;
	virtual void EndTabItem() = 0;
	virtual bool TabItemButton(
		const char* label, ImGuiTabItemFlags flags = 0
	) = 0;
	virtual void
	SetTabItemClosed(const char* tab_or_docked_window_label
	) = 0;

// TODO: implement docking
// preprocessor for enabling
#ifdef KOTEK_USE_IMGUI_DOCKING
	virtual ImGuiID DockSpace(
		ImGuiID id,
		const ImVec2& size = ImVec2(0, 0),
		ImGuiDockNodeFlags flags = 0,
		const ImGuiWindowClass* window_class = NULL
	) = 0;
	virtual ImGuiID DockSpaceOverViewport(
		const ImGuiViewport* viewport = NULL,
		ImGuiDockNodeFlags flags = 0,
		const ImGuiWindowClass* window_class = NULL
	) = 0;
	virtual void SetNextWindowDockID(
		ImGuiID dock_id, ImGuiCond cond = 0
	) = 0;
	virtual void
	SetNextWindowClass(const ImGuiWindowClass* window_class
	) = 0;
	virtual ImGuiID GetWindowDockID() = 0;
	virtual bool IsWindowDocked() = 0;
#endif

	virtual void LogToTTY(int auto_open_depth = -1) = 0;
	virtual void LogToFile(
		int auto_open_depth = -1, const char* filename = NULL
	) = 0;
	virtual void LogToClipboard(int auto_open_depth = -1) = 0;
	virtual void LogFinish() = 0;
	virtual void LogButtons() = 0;
	virtual void LogText(const char* fmt, ...) = 0;
	virtual void LogTextV(const char* fmt, va_list args) = 0;

	virtual bool
	BeginDragDropSource(ImGuiDragDropFlags flags = 0) = 0;
	virtual bool SetDragDropPayload(
		const char* type,
		const void* data,
		size_t sz,
		ImGuiCond cond = 0
	) = 0;
	virtual void EndDragDropSource() = 0;
	virtual bool BeginDragDropTarget() = 0;
	virtual const ImGuiPayload* AcceptDragDropPayload(
		const char* type, ImGuiDragDropFlags flags = 0
	) = 0;
	virtual void EndDragDropTarget() = 0;
	virtual const ImGuiPayload* GetDragDropPayload() = 0;

	virtual void BeginDisabled(bool disabled = true) = 0;
	virtual void EndDisabled() = 0;

	virtual void PushClipRect(
		const ImVec2& clip_rect_min,
		const ImVec2& clip_rect_max,
		bool intersect_with_current_clip_rect
	) = 0;
	virtual void PopClipRect() = 0;

	virtual void SetItemDefaultFocus() = 0;
	virtual void SetKeyboardFocusHere(int offset = 0) = 0;

	virtual bool IsItemHovered(ImGuiHoveredFlags flags = 0) = 0;
	virtual bool IsItemActive() = 0;
	virtual bool IsItemFocused() = 0;
	virtual bool
	IsItemClicked(ImGuiMouseButton mouse_button = 0) = 0;
	virtual bool IsItemVisible() = 0;
	virtual bool IsItemEdited() = 0;
	virtual bool IsItemActivated() = 0;
	virtual bool IsItemDeactivated() = 0;
	virtual bool IsItemDeactivatedAfterEdit() = 0;
	virtual bool IsItemToggledOpen() = 0;
	virtual bool IsAnyItemHovered() = 0;
	virtual bool IsAnyItemActive() = 0;
	virtual bool IsAnyItemFocused() = 0;
	virtual ImVec2 GetItemRectMin() = 0;
	virtual ImVec2 GetItemRectMax() = 0;
	virtual ImVec2 GetItemRectSize() = 0;
	virtual void SetItemAllowOverlap() = 0;

	virtual ImGuiViewport* GetMainViewport() = 0;

	virtual bool IsRectVisible(const ImVec2& size) = 0;
	virtual bool IsRectVisible(
		const ImVec2& rect_min, const ImVec2& rect_max
	) = 0;
	virtual double GetTime() = 0;
	virtual int GetFrameCount() = 0;
	virtual ImDrawList* GetBackgroundDrawList() = 0;
	virtual ImDrawList* GetForegroundDrawList() = 0;
	virtual ImDrawList*
	GetBackgroundDrawList(ImGuiViewport* viewport) = 0;
	virtual ImDrawList*
	GetForegroundDrawList(ImGuiViewport* viewport) = 0;
	virtual ImDrawListSharedData* GetDrawListSharedData() = 0;
	virtual const char* GetStyleColorName(ImGuiCol idx) = 0;
	virtual void SetStateStorage(ImGuiStorage* storage) = 0;
	virtual ImGuiStorage* GetStateStorage() = 0;
	virtual bool BeginChildFrame(
		ImGuiID id,
		const ImVec2& size,
		ImGuiWindowFlags flags = 0
	) = 0;
	virtual void EndChildFrame() = 0;

	virtual ImVec2 CalcTextSize(
		const char* text,
		const char* text_end = NULL,
		bool hide_text_after_double_hash = false,
		float wrap_width = -1.0f
	) = 0;

	virtual ImVec4 ColorConvertU32ToFloat4(ImU32 in) = 0;
	virtual ImU32 ColorConvertFloat4ToU32(const ImVec4& in) = 0;
	virtual void ColorConvertRGBtoHSV(
		float r,
		float g,
		float b,
		float& out_h,
		float& out_s,
		float& out_v
	) = 0;
	virtual void ColorConvertHSVtoRGB(
		float h,
		float s,
		float v,
		float& out_r,
		float& out_g,
		float& out_b
	) = 0;

	virtual int GetKeyIndex(ImGuiKey imgui_key) = 0;
	virtual bool IsKeyDown(int user_key_index) = 0;
	virtual bool
	IsKeyPressed(int user_key_index, bool repeat = true) = 0;
	virtual bool IsKeyReleased(int user_key_index) = 0;
	virtual int GetKeyPressedAmount(
		int key_index, float repeat_delay, float rate
	) = 0;
	virtual void SetNextFrameWantCaptureKeyboard(
		bool want_capture_keyboard_value = true
	) = 0;

	virtual bool IsMouseDown(ImGuiMouseButton button) = 0;
	virtual bool IsMouseClicked(
		ImGuiMouseButton button, bool repeat = false
	) = 0;
	virtual bool IsMouseReleased(ImGuiMouseButton button) = 0;
	virtual bool IsMouseDoubleClicked(ImGuiMouseButton button
	) = 0;
	virtual bool IsMouseHoveringRect(
		const ImVec2& r_min,
		const ImVec2& r_max,
		bool clip = true
	) = 0;
	virtual bool
	IsMousePosValid(const ImVec2* mouse_pos = NULL) = 0;
	virtual bool IsAnyMouseDown() = 0;
	virtual ImVec2 GetMousePos() = 0;
	virtual ImVec2 GetMousePosOnOpeningCurrentPopup() = 0;
	virtual bool IsMouseDragging(
		ImGuiMouseButton button, float lock_threshold = -1.0f
	) = 0;
	virtual ImVec2 GetMouseDragDelta(
		ImGuiMouseButton button = 0,
		float lock_threshold = -1.0f
	) = 0;
	virtual void
	ResetMouseDragDelta(ImGuiMouseButton button = 0) = 0;
	virtual ImGuiMouseCursor GetMouseCursor() = 0;
	virtual void SetMouseCursor(ImGuiMouseCursor cursor_type
	) = 0;
	virtual void SetNextFrameWantCaptureMouse(
		bool want_capture_mouse_value = true
	) = 0;

	virtual const char* GetClipboardText() = 0;
	virtual void SetClipboardText(const char* text) = 0;

	virtual void
	LoadIniSettingsFromDisk(const char* ini_filename) = 0;
	virtual void LoadIniSettingsFromMemory(
		const char* ini_data, size_t ini_size = 0
	) = 0;
	virtual void SaveIniSettingsToDisk(const char* ini_filename
	) = 0;
	virtual const char*
	SaveIniSettingsToMemory(size_t* out_ini_size = NULL) = 0;

	virtual bool DebugCheckVersionAndDataLayout(
		const char* version_str,
		size_t sz_io,
		size_t sz_style,
		size_t sz_vec2,
		size_t sz_vec4,
		size_t sz_drawvert,
		size_t sz_drawidx
	) = 0;

	virtual void SetAllocatorFunctions(
		ImGuiMemAllocFunc alloc_func,
		ImGuiMemFreeFunc free_func,
		void* user_data = NULL
	) = 0;
	virtual void GetAllocatorFunctions(
		ImGuiMemAllocFunc* p_alloc_func,
		ImGuiMemFreeFunc* p_free_func,
		void** p_user_data
	) = 0;
	virtual void* MemAlloc(size_t size) = 0;
	virtual void MemFree(void* ptr) = 0;

#ifdef KOTEK_USE_IMGUI_DOCKING
	virtual ImGuiPlatformIO& GetPlatformIO() = 0;
#endif

	virtual void UpdatePlatformWindows() = 0;
	virtual void RenderPlatformWindowsDefault(
		void* platform_render_arg = NULL,
		void* renderer_render_arg = NULL
	) = 0;
	virtual void DestroyPlatformWindows() = 0;
	virtual ImGuiViewport* FindViewportByID(ImGuiID id) = 0;
	virtual ImGuiViewport*
	FindViewportByPlatformHandle(void* platform_handle) = 0;
};

bool InitializeModule_Core_API(ktkMainManager*);
bool ShutdownModule_Core_API(ktkMainManager*);
bool SerializeModule_Core_API(ktkMainManager*);
bool DeserializeModule_Core_API(ktkMainManager*);

KOTEK_END_NAMESPACE_CORE
KOTEK_END_NAMESPACE_KOTEK
