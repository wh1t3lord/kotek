#include "../include/kotek_memory_tracker.h"
#include <kotek.core.defines.static.os/include/kotek_core_defines_static_os.h>

#if defined(KOTEK_USE_MEMORY_TRACKER) && defined(KOTEK_PLATFORM_WINDOWS)
	#include <Windows.h>
	#include <DbgHelp.h>
	#include <malloc.h>
	#if defined(KOTEK_DEBUG)
		#include <crtdbg.h>
	#endif
	#include <new>
	#include <new.h>
	#include <cstring>

extern "C" void* __cdecl _malloc_base(size_t);
extern "C" void __cdecl _free_base(void*);
extern "C" void* __cdecl _calloc_base(size_t, size_t);
extern "C" void* __cdecl _realloc_base(void*, size_t);

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK
namespace memory
{
	namespace
	{
		const uint32_t k_registry_magic = 0x4B544C4Bu;
		const uint32_t k_registry_version = 1u;

		struct ktkMemoryTrackerEntry
		{
			void* address;
			uint64_t size;
			uint64_t sequence;
			uint32_t module_id;
			uint16_t stack_count;
			uint8_t kind;
			uint8_t reserved;
			void* stack[KOTEK_DEF_MEMORY_TRACKER_STACK_DEPTH];
			char module_name[KOTEK_DEF_MEMORY_TRACKER_MODULE_NAME_LENGTH];
		};

		struct ktkMemoryTrackerRegistry
		{
			volatile LONG magic;
			uint32_t version;
			uint32_t next_module_id;
			uint32_t attached_modules;
			uint32_t exit_requested;
			uint32_t reserved;
			uint64_t live_count;
			uint64_t live_bytes;
			uint64_t total_allocations;
			uint64_t total_frees;
			uint64_t unknown_frees;
			uint64_t overflow_count;
			uint64_t error_count;
			uint64_t unloaded_module_leaks;
			uint64_t next_sequence;
			void* duplicate_address;
			uint8_t duplicate_kind;
			uint16_t duplicate_stack_count;
			void* duplicate_stack[KOTEK_DEF_MEMORY_TRACKER_STACK_DEPTH];
			uint16_t original_stack_count;
			void* original_stack[KOTEK_DEF_MEMORY_TRACKER_STACK_DEPTH];
			char original_module[KOTEK_DEF_MEMORY_TRACKER_MODULE_NAME_LENGTH];
			struct ktkMemoryTrackerEvent
			{
				void* address;
				const void* stack_site;
				uint8_t type;
			};
			ktkMemoryTrackerEvent events[256];
			uint32_t next_event;
			ktkMemoryAllocationCounter counter;
			ktkMemoryTrackerEntry entries[
				KOTEK_DEF_MEMORY_TRACKER_MAX_LIVE_ALLOCATIONS];
		};

		struct ktkMemoryTrackerModuleContext
		{
			volatile LONG state;
			HANDLE mapping;
			HANDLE mutex;
			ktkMemoryTrackerRegistry* registry;
			uint32_t module_id;
			bool process_owner;
			bool module_runtime;
			bool exit_callback_registered;
			uint64_t reported_live_count;
			uint64_t reported_live_bytes;
			uint64_t crt_residual_count;
			uint64_t crt_residual_bytes;
			char module_name[KOTEK_DEF_MEMORY_TRACKER_MODULE_NAME_LENGTH];
		};

		// K27's explicit diagnostic exception to the no-mutable-global rule:
		// one access context per binary, initialized by its first C++ owner,
		// and one shared registry per process. The mapping itself owns all live
		// allocation data; no STL/CRT allocation is used here.
		ktkMemoryTrackerModuleContext g_context = {};
		__declspec(thread) uint32_t g_tracker_depth = 0;

		class ktkMemoryTrackerGuard
		{
		public:
			ktkMemoryTrackerGuard() { ++g_tracker_depth; }
			~ktkMemoryTrackerGuard() { --g_tracker_depth; }
		};

		bool is_process_residual_stack(HANDLE process,
			const void* const* p_stack, uint16_t stack_count);

		void copy_text(char* p_destination, size_t capacity, const char* p_text)
		{
			if (!p_destination || capacity == 0)
				return;

			size_t index = 0;
			if (p_text)
			{
				for (; index + 1 < capacity && p_text[index]; ++index)
					p_destination[index] = p_text[index];
			}
			p_destination[index] = '\0';
		}

		void append_wide(wchar_t* p_destination, size_t capacity,
			const wchar_t* p_text)
		{
			size_t length = 0;
			while (length < capacity && p_destination[length])
				++length;
			if (length == capacity)
				return;

			size_t index = 0;
			for (; length + 1 < capacity && p_text[index]; ++index, ++length)
				p_destination[length] = p_text[index];
			p_destination[length] = L'\0';
		}

		void append_wide_number(wchar_t* p_destination, size_t capacity,
			uint32_t value)
		{
			wchar_t digits[16];
			size_t count = 0;
			do
			{
				digits[count++] = static_cast<wchar_t>(L'0' + value % 10);
				value /= 10;
			} while (value && count < 16);

			wchar_t number[16];
			for (size_t index = 0; index < count; ++index)
				number[index] = digits[count - index - 1];
			number[count] = L'\0';
			append_wide(p_destination, capacity, number);
		}

		void make_object_name(wchar_t* p_destination, size_t capacity,
			const wchar_t* p_suffix)
		{
			p_destination[0] = L'\0';
			append_wide(p_destination, capacity,
				L"Local\\Kotek.Memory.Tracker.");
			append_wide_number(p_destination, capacity,
				static_cast<uint32_t>(GetCurrentProcessId()));
			append_wide(p_destination, capacity, p_suffix);
		}

		void write_text(const char* p_text, size_t length)
		{
			if (!p_text || length == 0)
				return;

			HANDLE output = GetStdHandle(STD_ERROR_HANDLE);
			if (output == INVALID_HANDLE_VALUE || !output)
				return;

			DWORD written = 0;
			WriteFile(output, p_text, static_cast<DWORD>(length), &written,
				nullptr);
		}

		class ktkMemoryTrackerLine
		{
		public:
			ktkMemoryTrackerLine() : length(0) { data[0] = '\0'; }

			void text(const char* p_text)
			{
				if (!p_text)
					return;
				while (*p_text && length + 1 < sizeof(data))
					data[length++] = *p_text++;
				data[length] = '\0';
			}

			void character(char value)
			{
				if (length + 1 < sizeof(data))
				{
					data[length++] = value;
					data[length] = '\0';
				}
			}

			void number(uint64_t value)
			{
				char digits[32];
				size_t count = 0;
				do
				{
					digits[count++] = static_cast<char>('0' + value % 10);
					value /= 10;
				} while (value && count < sizeof(digits));

				while (count)
					character(digits[--count]);
			}

			void hexadecimal(const void* p_value)
			{
				static const char digits[] = "0123456789abcdef";
				uintptr_t value = reinterpret_cast<uintptr_t>(p_value);
				text("0x");
				for (size_t index = 0; index < sizeof(uintptr_t) * 2; ++index)
				{
					const size_t shift =
						(sizeof(uintptr_t) * 2 - index - 1) * 4;
					character(digits[(value >> shift) & 0xF]);
				}
			}

			void emit()
			{
				text("\r\n");
				write_text(data, length);
			}

		private:
			char data[1024];
			size_t length;
		};

		const char* kind_name(uint8_t kind)
		{
			switch (static_cast<ktkMemoryAllocationKind>(kind))
			{
			case ktkMemoryAllocationKind::kNew:
				return "new";
			case ktkMemoryAllocationKind::kNewArray:
				return "new[]";
			case ktkMemoryAllocationKind::kMalloc:
				return "malloc";
			case ktkMemoryAllocationKind::kCalloc:
				return "calloc";
			case ktkMemoryAllocationKind::kRealloc:
				return "realloc";
			case ktkMemoryAllocationKind::kStrdup:
				return "strdup";
			case ktkMemoryAllocationKind::kAlignedNew:
				return "aligned new";
			case ktkMemoryAllocationKind::kAlignedNewArray:
				return "aligned new[]";
			default:
				return "unknown";
			}
		}

		void identify_module(const void* p_module_address)
		{
			HMODULE module = nullptr;
			const void* p_address =
				p_module_address ? p_module_address : &g_context;
			if (GetModuleHandleExA(
					GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
						GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
					reinterpret_cast<LPCSTR>(p_address), &module))
			{
				char path[MAX_PATH];
				const DWORD length =
					GetModuleFileNameA(module, path, MAX_PATH);
				if (length && length < MAX_PATH)
				{
					const char* p_name = path;
					for (DWORD index = 0; index < length; ++index)
					{
						if (path[index] == '\\' || path[index] == '/')
							p_name = path + index + 1;
					}
					copy_text(g_context.module_name,
						sizeof(g_context.module_name), p_name);
					return;
				}
			}
			copy_text(g_context.module_name, sizeof(g_context.module_name),
				"unknown-module");
		}

		bool lock_registry()
		{
			if (!g_context.mutex)
				return false;
			const DWORD result = WaitForSingleObject(g_context.mutex, INFINITE);
			return result == WAIT_OBJECT_0 || result == WAIT_ABANDONED;
		}

		void unlock_registry()
		{
			if (g_context.mutex)
				ReleaseMutex(g_context.mutex);
		}

		void release_context()
		{
			if (g_context.registry)
				UnmapViewOfFile(g_context.registry);
			if (g_context.mapping)
				CloseHandle(g_context.mapping);
			if (g_context.mutex)
				CloseHandle(g_context.mutex);
			g_context.registry = nullptr;
			g_context.mapping = nullptr;
			g_context.mutex = nullptr;
			g_context.state = 3;
		}

		bool initialize_context(const void* p_module_address)
		{
			if (g_context.state == 2)
				return true;
			if (g_context.state == 3)
				return false;

			LONG expected = 0;
			if (InterlockedCompareExchange(&g_context.state, 1, expected) !=
				expected)
			{
				while (g_context.state == 1)
					Sleep(0);
				return g_context.state == 2;
			}

			ktkMemoryTrackerGuard guard;
			identify_module(p_module_address);

			wchar_t mutex_name[96];
			wchar_t mapping_name[96];
			make_object_name(mutex_name, 96, L".mutex");
			make_object_name(mapping_name, 96, L".mapping");

			g_context.mutex = CreateMutexW(nullptr, FALSE, mutex_name);
			if (!g_context.mutex || !lock_registry())
			{
				release_context();
				return false;
			}

			ULARGE_INTEGER mapping_size;
			mapping_size.QuadPart = sizeof(ktkMemoryTrackerRegistry);
			g_context.mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr,
				PAGE_READWRITE, mapping_size.HighPart, mapping_size.LowPart,
				mapping_name);
			if (!g_context.mapping)
			{
				unlock_registry();
				release_context();
				return false;
			}

			g_context.registry =
				static_cast<ktkMemoryTrackerRegistry*>(MapViewOfFile(
					g_context.mapping, FILE_MAP_ALL_ACCESS, 0, 0,
					sizeof(ktkMemoryTrackerRegistry)));
			if (!g_context.registry)
			{
				unlock_registry();
				release_context();
				return false;
			}

			ktkMemoryTrackerRegistry* p_registry = g_context.registry;
			if (p_registry->magic != static_cast<LONG>(k_registry_magic))
			{
				ZeroMemory(p_registry, sizeof(*p_registry));
				new (&p_registry->counter) ktkMemoryAllocationCounter();
				p_registry->version = k_registry_version;
				p_registry->next_module_id = 1;
				p_registry->next_sequence = 1;
				p_registry->counter.current_process = GetCurrentProcessId();
				copy_text(p_registry->counter.module_name,
					sizeof(p_registry->counter.module_name), "process");
				InterlockedExchange(&p_registry->magic, k_registry_magic);
			}

			g_context.module_id = p_registry->next_module_id++;
			unlock_registry();
			g_context.state = 2;
			return true;
		}

		size_t pointer_hash(const void* p_address)
		{
			uintptr_t value = reinterpret_cast<uintptr_t>(p_address) >> 4;
			value ^= value >> 17;
			value *= static_cast<uintptr_t>(0x9E3779B1u);
			value ^= value >> 13;
			return static_cast<size_t>(value) &
				(KOTEK_DEF_MEMORY_TRACKER_MAX_LIVE_ALLOCATIONS - 1);
		}

		bool is_tombstone(const void* p_address)
		{
			return p_address == reinterpret_cast<void*>(
								 static_cast<uintptr_t>(1));
		}

		ktkMemoryTrackerEntry* find_entry(const void* p_address)
		{
			ktkMemoryTrackerRegistry* p_registry = g_context.registry;
			const size_t start = pointer_hash(p_address);
			for (size_t probe = 0;
				 probe < KOTEK_DEF_MEMORY_TRACKER_MAX_LIVE_ALLOCATIONS; ++probe)
			{
				ktkMemoryTrackerEntry& entry = p_registry->entries[
					(start + probe) & (KOTEK_DEF_MEMORY_TRACKER_MAX_LIVE_ALLOCATIONS -
						1)];
				if (!entry.address)
					return nullptr;
				if (entry.address == p_address)
					return &entry;
			}
			return nullptr;
		}

		ktkMemoryTrackerEntry* insert_entry(void* p_address, uint64_t size,
			ktkMemoryAllocationKind kind, const void* const* p_stack,
			uint16_t stack_count)
		{
			ktkMemoryTrackerRegistry* p_registry = g_context.registry;
			const size_t start = pointer_hash(p_address);
			ktkMemoryTrackerEntry* p_tombstone = nullptr;
			for (size_t probe = 0;
				 probe < KOTEK_DEF_MEMORY_TRACKER_MAX_LIVE_ALLOCATIONS; ++probe)
			{
				ktkMemoryTrackerEntry& entry = p_registry->entries[
					(start + probe) & (KOTEK_DEF_MEMORY_TRACKER_MAX_LIVE_ALLOCATIONS -
						1)];
				if (!entry.address)
				{
					ktkMemoryTrackerEntry* p_result =
						p_tombstone ? p_tombstone : &entry;
					p_result->address = p_address;
					p_result->size = size;
					p_result->sequence = p_registry->next_sequence++;
					p_result->module_id = g_context.module_id;
					p_result->kind = static_cast<uint8_t>(kind);
					p_result->stack_count = stack_count;
					for (uint16_t index = 0; index < stack_count; ++index)
						p_result->stack[index] = const_cast<void*>(p_stack[index]);
					copy_text(p_result->module_name,
						sizeof(p_result->module_name), g_context.module_name);
					return p_result;
				}
				if (is_tombstone(entry.address) && !p_tombstone)
					p_tombstone = &entry;
			}

			if (p_tombstone)
			{
				p_tombstone->address = p_address;
				p_tombstone->size = size;
				p_tombstone->sequence = p_registry->next_sequence++;
				p_tombstone->module_id = g_context.module_id;
				p_tombstone->kind = static_cast<uint8_t>(kind);
				p_tombstone->stack_count = stack_count;
				for (uint16_t index = 0; index < stack_count; ++index)
					p_tombstone->stack[index] = const_cast<void*>(p_stack[index]);
				copy_text(p_tombstone->module_name,
					sizeof(p_tombstone->module_name), g_context.module_name);
				return p_tombstone;
			}
			return nullptr;
		}

		void remove_entry(ktkMemoryTrackerEntry* p_entry)
		{
			p_entry->address = reinterpret_cast<void*>(
				static_cast<uintptr_t>(1));
		}

		void account_allocation(ktkMemoryAllocationKind kind, uint64_t size)
		{
			ktkMemoryTrackerRegistry* p_registry = g_context.registry;
			++p_registry->live_count;
			p_registry->live_bytes += size;
			++p_registry->total_allocations;
			++p_registry->counter.allocation_count;
			if (kind == ktkMemoryAllocationKind::kNew ||
				kind == ktkMemoryAllocationKind::kAlignedNew)
				++p_registry->counter.new_count;
			else if (kind == ktkMemoryAllocationKind::kNewArray ||
				kind == ktkMemoryAllocationKind::kAlignedNewArray)
				++p_registry->counter.new_brackets_count;
		}

		void account_free(uint8_t kind, uint64_t size)
		{
			ktkMemoryTrackerRegistry* p_registry = g_context.registry;
			if (p_registry->live_count)
				--p_registry->live_count;
			else
				++p_registry->error_count;
			p_registry->live_bytes -= size;
			++p_registry->total_frees;
			const ktkMemoryAllocationKind allocation_kind =
				static_cast<ktkMemoryAllocationKind>(kind);
			if (allocation_kind == ktkMemoryAllocationKind::kNew ||
				allocation_kind == ktkMemoryAllocationKind::kAlignedNew)
				++p_registry->counter.delete_count;
			else if (allocation_kind == ktkMemoryAllocationKind::kNewArray ||
				allocation_kind == ktkMemoryAllocationKind::kAlignedNewArray)
				++p_registry->counter.delete_brackets_count;
		}

		void record_event(void* p_address, const void* p_stack_site, uint8_t type)
		{
			ktkMemoryTrackerRegistry* p_registry = g_context.registry;
			ktkMemoryTrackerRegistry::ktkMemoryTrackerEvent& event =
				p_registry->events[p_registry->next_event++ & 0xFFu];
			event.address = p_address;
			event.stack_site = p_stack_site;
			event.type = type;
		}

		void track_allocation(void* p_address, uint64_t size,
			ktkMemoryAllocationKind kind)
		{
			if (!p_address || g_context.state != 2)
				return;

			void* stack[KOTEK_DEF_MEMORY_TRACKER_STACK_DEPTH];
			const USHORT captured = CaptureStackBackTrace(
				2, KOTEK_DEF_MEMORY_TRACKER_STACK_DEPTH, stack, nullptr);
			if (!lock_registry())
				return;

			record_event(p_address, stack[0], 1);
			const ktkMemoryTrackerEntry* p_original = find_entry(p_address);
			if (p_original)
			{
				HANDLE process = GetCurrentProcess();
				SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS |
					SYMOPT_LOAD_LINES);
				const BOOL symbols_initialized =
					SymInitialize(process, nullptr, TRUE);
				const bool is_crt_residual = is_process_residual_stack(
					process, p_original->stack, p_original->stack_count);
				if (symbols_initialized)
					SymCleanup(process);

				if (is_crt_residual)
				{
					// CRT freed its process-lifetime block outside our hooks. Close
					// that stale entry before accounting the reused address.
					account_free(p_original->kind, p_original->size);
					remove_entry(const_cast<ktkMemoryTrackerEntry*>(p_original));
					if (insert_entry(p_address, size, kind, stack,
							static_cast<uint16_t>(captured)))
						account_allocation(kind, size);
					else
					{
						++g_context.registry->overflow_count;
						++g_context.registry->error_count;
					}
				}
				else
				{
					if (g_context.registry->error_count == 0)
					{
						ktkMemoryTrackerLine duplicate;
						duplicate.text("[kotek.memory] first duplicate allocation ");
						duplicate.hexadecimal(p_address);
						duplicate.emit();
					}
					++g_context.registry->error_count;
					g_context.registry->duplicate_address = p_address;
					g_context.registry->duplicate_kind = static_cast<uint8_t>(kind);
					g_context.registry->duplicate_stack_count =
						static_cast<uint16_t>(captured);
					for (uint16_t index = 0; index < captured; ++index)
						g_context.registry->duplicate_stack[index] = stack[index];
					g_context.registry->original_stack_count =
						p_original->stack_count;
					for (uint16_t index = 0; index < p_original->stack_count;
						 ++index)
						g_context.registry->original_stack[index] =
							p_original->stack[index];
					copy_text(g_context.registry->original_module,
						sizeof(g_context.registry->original_module),
						p_original->module_name);
				}
			}
			else if (insert_entry(p_address, size, kind, stack,
						 static_cast<uint16_t>(captured)))
			{
				account_allocation(kind, size);
			}
			else
			{
				++g_context.registry->overflow_count;
				++g_context.registry->error_count;
			}
			unlock_registry();
		}

		void track_free(void* p_address)
		{
			if (!p_address || g_context.state != 2)
				return;
			if (!lock_registry())
				return;

			record_event(p_address, nullptr, 0);
			ktkMemoryTrackerEntry* p_entry = find_entry(p_address);
			if (p_entry)
			{
				account_free(p_entry->kind, p_entry->size);
				remove_entry(p_entry);
			}
			else
			{
				++g_context.registry->unknown_frees;
			}
			unlock_registry();
		}

		void track_reallocation(void* p_old_address, void* p_new_address,
			uint64_t new_size)
		{
			if (!p_new_address || g_context.state != 2)
				return;
			void* stack[KOTEK_DEF_MEMORY_TRACKER_STACK_DEPTH];
			const USHORT captured = CaptureStackBackTrace(
				2, KOTEK_DEF_MEMORY_TRACKER_STACK_DEPTH, stack, nullptr);
			if (!lock_registry())
				return;

			record_event(p_old_address, stack[0],
				p_old_address == p_new_address ? 2 : 3);
			ktkMemoryTrackerEntry* p_old =
				p_old_address ? find_entry(p_old_address) : nullptr;
			if (p_old)
			{
				const uint8_t old_kind = p_old->kind;
				const uint64_t old_size = p_old->size;
				if (p_old_address == p_new_address)
				{
					g_context.registry->live_bytes -= old_size;
					g_context.registry->live_bytes += new_size;
					p_old->size = new_size;
				}
				else
				{
					account_free(old_kind, old_size);
					remove_entry(p_old);
					if (insert_entry(p_new_address, new_size,
							ktkMemoryAllocationKind::kRealloc, stack,
							static_cast<uint16_t>(captured)))
					{
						account_allocation(ktkMemoryAllocationKind::kRealloc,
							new_size);
					}
					else
					{
						++g_context.registry->overflow_count;
						++g_context.registry->error_count;
					}
				}
			}
			else
			{
				if (p_old_address)
					++g_context.registry->unknown_frees;
				if (insert_entry(p_new_address, new_size,
						ktkMemoryAllocationKind::kRealloc, stack,
						static_cast<uint16_t>(captured)))
				{
					account_allocation(ktkMemoryAllocationKind::kRealloc,
						new_size);
				}
				else
				{
					++g_context.registry->overflow_count;
					++g_context.registry->error_count;
				}
			}
			unlock_registry();
		}

		void* raw_malloc(size_t size)
		{
		#if defined(KOTEK_DEBUG)
			return _malloc_dbg(size, _NORMAL_BLOCK, nullptr, 0);
		#else
			return _malloc_base(size);
		#endif
		}

		void raw_free(void* p_address)
		{
		#if defined(KOTEK_DEBUG)
			_free_dbg(p_address, _NORMAL_BLOCK);
		#else
			_free_base(p_address);
		#endif
		}

		void* raw_calloc(size_t count, size_t size)
		{
		#if defined(KOTEK_DEBUG)
			return _calloc_dbg(count, size, _NORMAL_BLOCK, nullptr, 0);
		#else
			return _calloc_base(count, size);
		#endif
		}

		void* raw_realloc(void* p_address, size_t size)
		{
		#if defined(KOTEK_DEBUG)
			return _realloc_dbg(p_address, size, _NORMAL_BLOCK, nullptr, 0);
		#else
			return _realloc_base(p_address, size);
		#endif
		}

		void* raw_aligned_malloc(size_t size, size_t alignment)
		{
		#if defined(KOTEK_DEBUG)
			return _aligned_malloc_dbg(size, alignment, nullptr, 0);
		#else
			return _aligned_malloc(size, alignment);
		#endif
		}

		void raw_aligned_free(void* p_address)
		{
		#if defined(KOTEK_DEBUG)
			_aligned_free_dbg(p_address);
		#else
			_aligned_free(p_address);
		#endif
		}

		void* allocate(uint64_t size, ktkMemoryAllocationKind kind)
		{
			if (g_tracker_depth)
				return raw_malloc(static_cast<size_t>(size));

			ktkMemoryTrackerGuard guard;
			void* p_result = raw_malloc(static_cast<size_t>(size));
			track_allocation(p_result, size, kind);
			return p_result;
		}

		void deallocate(void* p_address)
		{
			if (g_tracker_depth)
			{
				raw_free(p_address);
				return;
			}

			ktkMemoryTrackerGuard guard;
			track_free(p_address);
			raw_free(p_address);
		}

		void* reallocate(void* p_address, uint64_t new_size)
		{
			if (new_size == 0)
			{
				deallocate(p_address);
				return nullptr;
			}
			if (g_tracker_depth)
				return raw_realloc(p_address, static_cast<size_t>(new_size));

			ktkMemoryTrackerGuard guard;
			void* p_result = raw_realloc(p_address, static_cast<size_t>(new_size));
			if (p_result)
				track_reallocation(p_address, p_result, new_size);
			return p_result;
		}

		void* allocate_zeroed(uint64_t count, uint64_t size)
		{
			if (g_tracker_depth)
				return raw_calloc(static_cast<size_t>(count),
					static_cast<size_t>(size));

			ktkMemoryTrackerGuard guard;
			void* p_result = raw_calloc(
				static_cast<size_t>(count), static_cast<size_t>(size));
			track_allocation(p_result, count * size,
				ktkMemoryAllocationKind::kCalloc);
			return p_result;
		}

		void* allocate_aligned(uint64_t size, size_t alignment,
			ktkMemoryAllocationKind kind)
		{
			if (g_tracker_depth)
				return raw_aligned_malloc(static_cast<size_t>(size), alignment);

			ktkMemoryTrackerGuard guard;
			void* p_result =
				raw_aligned_malloc(static_cast<size_t>(size), alignment);
			track_allocation(p_result, size, kind);
			return p_result;
		}

		void deallocate_aligned(void* p_address)
		{
			if (g_tracker_depth)
			{
				raw_aligned_free(p_address);
				return;
			}

			ktkMemoryTrackerGuard guard;
			track_free(p_address);
			raw_aligned_free(p_address);
		}

		void* allocate_throwing(uint64_t size, ktkMemoryAllocationKind kind,
			size_t alignment = 0)
		{
			for (;;)
			{
				void* p_result = alignment
					? allocate_aligned(size, alignment, kind)
					: allocate(size, kind);
				if (p_result)
					return p_result;
				if (_callnewh(static_cast<size_t>(size)) == 0)
				{
					// Replacement throwing-new must retain the standard bad_alloc
					// contract; this is a language boundary, not engine control flow.
					throw std::bad_alloc();
				}
			}
		}

		bool text_starts_with(const char* p_text, const char* p_prefix)
		{
			if (!p_text || !p_prefix)
				return false;
			size_t index = 0;
			while (p_prefix[index])
			{
				if (p_text[index] != p_prefix[index])
					return false;
				++index;
			}
			return true;
		}

		bool is_process_residual_symbol(HANDLE process, const void* p_address)
		{
			char symbol_storage[sizeof(SYMBOL_INFO) + 255] = {};
			PSYMBOL_INFO p_symbol =
				reinterpret_cast<PSYMBOL_INFO>(symbol_storage);
			p_symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
			p_symbol->MaxNameLen = 255;
			DWORD64 displacement = 0;
			if (!SymFromAddr(process, reinterpret_cast<DWORD64>(p_address),
					&displacement, p_symbol))
				return false;

			// CRT/RTTI-owned process-lifetime allocations. These names do not
			// suppress engine, test, renderer or third-party allocations.
			return text_starts_with(p_symbol->Name, "__std_type_info_name") ||
				text_starts_with(p_symbol->Name, "common_dupenv_s") ||
				text_starts_with(p_symbol->Name, "__vcrt_getptd_noexit") ||
				text_starts_with(p_symbol->Name, "__vcrt_thread_attach") ||
				text_starts_with(p_symbol->Name,
					"__scrt_dllmain_crt_thread_attach");
		}

		bool is_process_residual_stack(HANDLE process,
			const void* const* p_stack, uint16_t stack_count)
		{
			if (!p_stack)
				return false;
			for (uint16_t index = 0; index < stack_count; ++index)
			{
				if (is_process_residual_symbol(process, p_stack[index]))
					return true;
			}
			return false;
		}

		void report_stack_frame(HANDLE process, const void* p_address)
		{
			ktkMemoryTrackerLine line;
			line.text("[kotek.memory] frame ");
			line.hexadecimal(p_address);

			char symbol_storage[sizeof(SYMBOL_INFO) + 255] = {};
			PSYMBOL_INFO p_symbol =
				reinterpret_cast<PSYMBOL_INFO>(symbol_storage);
			p_symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
			p_symbol->MaxNameLen = 255;
			DWORD64 displacement = 0;
			if (SymFromAddr(process, reinterpret_cast<DWORD64>(p_address),
					&displacement, p_symbol))
			{
				line.character(' ');
				line.text(p_symbol->Name);
			}

			IMAGEHLP_LINE64 source = {};
			source.SizeOfStruct = sizeof(source);
			DWORD source_displacement = 0;
			if (SymGetLineFromAddr64(process,
					reinterpret_cast<DWORD64>(p_address), &source_displacement,
					&source))
			{
				line.text(" ");
				line.text(source.FileName);
				line.character(':');
				line.number(source.LineNumber);
			}
			line.emit();
		}

		void report_registry()
		{
			if (g_context.state != 2 || !lock_registry())
				return;

			ktkMemoryTrackerGuard guard;
			HANDLE process = GetCurrentProcess();
			SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS |
				SYMOPT_LOAD_LINES);
			const BOOL symbols_initialized =
				SymInitialize(process, nullptr, TRUE);
			ktkMemoryTrackerRegistry* p_registry = g_context.registry;
			g_context.reported_live_count = 0;
			g_context.reported_live_bytes = 0;
			g_context.crt_residual_count = 0;
			g_context.crt_residual_bytes = 0;
			for (size_t index = 0;
				 index < KOTEK_DEF_MEMORY_TRACKER_MAX_LIVE_ALLOCATIONS; ++index)
			{
				const ktkMemoryTrackerEntry& entry = p_registry->entries[index];
				if (!entry.address || is_tombstone(entry.address))
					continue;
				if (is_process_residual_stack(
						process, entry.stack, entry.stack_count))
				{
					++g_context.crt_residual_count;
					g_context.crt_residual_bytes += entry.size;
				}
				else
				{
					++g_context.reported_live_count;
					g_context.reported_live_bytes += entry.size;
				}
			}

			ktkMemoryTrackerLine summary;
			summary.text("[kotek.memory] live=");
			summary.number(g_context.reported_live_count);
			summary.text(" bytes=");
			summary.number(g_context.reported_live_bytes);
			summary.text(" allocations=");
			summary.number(p_registry->total_allocations);
			summary.text(" frees=");
			summary.number(p_registry->total_frees);
			summary.text(" unknown_frees=");
			summary.number(p_registry->unknown_frees);
			summary.text(" overflow=");
			summary.number(p_registry->overflow_count);
			summary.text(" errors=");
			summary.number(p_registry->error_count);
			summary.text(" unloaded_module_leaks=");
			summary.number(p_registry->unloaded_module_leaks);
			summary.text(" crt_residuals=");
			summary.number(g_context.crt_residual_count);
			summary.text(" crt_residual_bytes=");
			summary.number(g_context.crt_residual_bytes);
			summary.emit();

			if (p_registry->duplicate_address)
			{
				ktkMemoryTrackerLine duplicate;
				duplicate.text("[kotek.memory] duplicate allocation ");
				duplicate.hexadecimal(p_registry->duplicate_address);
				duplicate.text(" kind=");
				duplicate.number(p_registry->duplicate_kind);
				duplicate.emit();
				for (uint16_t frame = 0; frame < p_registry->duplicate_stack_count;
					++frame)
					report_stack_frame(process, p_registry->duplicate_stack[frame]);
				ktkMemoryTrackerLine original_line;
				original_line.text("[kotek.memory] original allocation module=");
				original_line.text(p_registry->original_module);
				original_line.emit();
				for (uint16_t frame = 0; frame < p_registry->original_stack_count; ++frame)
					report_stack_frame(process, p_registry->original_stack[frame]);
				for (uint32_t index = 0; index < 256; ++index)
				{
					const ktkMemoryTrackerRegistry::ktkMemoryTrackerEvent& event =
						p_registry->events[index];
					if (event.address != p_registry->duplicate_address)
						continue;
					ktkMemoryTrackerLine event_line;
					event_line.text("[kotek.memory] event type=");
					event_line.number(event.type);
					event_line.emit();
					if (event.stack_site)
						report_stack_frame(process, event.stack_site);
				}
			}

			uint32_t reported = 0;
			for (size_t index = 0;
				 index < KOTEK_DEF_MEMORY_TRACKER_MAX_LIVE_ALLOCATIONS &&
				 reported < KOTEK_DEF_MEMORY_TRACKER_REPORT_LIMIT;
				 ++index)
			{
				const ktkMemoryTrackerEntry& entry = p_registry->entries[index];
				if (!entry.address || is_tombstone(entry.address) ||
					is_process_residual_stack(process, entry.stack, entry.stack_count))
					continue;
				++reported;

				ktkMemoryTrackerLine line;
				line.text("[kotek.memory] leak #");
				line.number(entry.sequence);
				line.character(' ');
				line.hexadecimal(entry.address);
				line.text(" size=");
				line.number(entry.size);
				line.text(" kind=");
				line.text(kind_name(entry.kind));
				line.text(" module=");
				line.text(entry.module_name);
				line.emit();

				for (uint16_t frame = 0; frame < entry.stack_count; ++frame)
					report_stack_frame(process, entry.stack[frame]);
			}

			if (g_context.reported_live_count > reported)
			{
				ktkMemoryTrackerLine remainder;
				remainder.text("[kotek.memory] report truncated; remaining=");
				remainder.number(g_context.reported_live_count - reported);
				remainder.emit();
			}
			if (symbols_initialized)
				SymCleanup(process);
			unlock_registry();
		}

		bool has_failures()
		{
			const ktkMemoryTrackerRegistry* p_registry = g_context.registry;
			return g_context.reported_live_count != 0 ||
				p_registry->overflow_count != 0 ||
				p_registry->error_count != 0 ||
				p_registry->unloaded_module_leaks != 0;
		}

		void finish_and_release(bool from_module)
		{
			report_registry();
			const bool failed = has_failures();
			release_context();
			if (failed)
			{
				if (from_module)
					TerminateProcess(GetCurrentProcess(),
						KOTEK_DEF_MEMORY_TRACKER_LEAK_EXIT_CODE);
				else
					ExitProcess(KOTEK_DEF_MEMORY_TRACKER_LEAK_EXIT_CODE);
			}
		}
	} // namespace

	ktkMemoryAllocationCounter* get_counter()
	{
		return g_context.state == 2 ? &g_context.registry->counter : nullptr;
	}

	uint64_t get_live_allocation_count()
	{
		return g_context.state == 2 ? g_context.registry->live_count : 0;
	}

	bool get_tracker_snapshot(ktkMemoryTrackerSnapshot* p_snapshot)
	{
		if (!p_snapshot || g_context.state != 2 || !lock_registry())
			return false;
		ktkMemoryTrackerGuard guard;
		const ktkMemoryTrackerRegistry* p_registry = g_context.registry;
		p_snapshot->live_count = p_registry->live_count;
		p_snapshot->live_bytes = p_registry->live_bytes;
		p_snapshot->total_allocations = p_registry->total_allocations;
		p_snapshot->total_frees = p_registry->total_frees;
		p_snapshot->unknown_frees = p_registry->unknown_frees;
		p_snapshot->overflow_count = p_registry->overflow_count;
		p_snapshot->error_count = p_registry->error_count;
		p_snapshot->unloaded_module_leaks = p_registry->unloaded_module_leaks;
		p_snapshot->attached_modules = p_registry->attached_modules;
		unlock_registry();
		return true;
	}

	void printLeaks()
	{
		report_registry();
	}

	void report_crash()
	{
		ktkMemoryTrackerGuard guard;
		void* stack[KOTEK_DEF_MEMORY_TRACKER_STACK_DEPTH];
		const USHORT captured = CaptureStackBackTrace(
			0, KOTEK_DEF_MEMORY_TRACKER_STACK_DEPTH, stack, nullptr);
		ktkMemoryTrackerLine header;
		header.text("[kotek.memory] crash stack");
		header.emit();
		HANDLE process = GetCurrentProcess();
		SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS |
			SYMOPT_LOAD_LINES);
		const BOOL symbols_initialized = SymInitialize(process, nullptr, TRUE);
		for (USHORT frame = 0; frame < captured; ++frame)
			report_stack_frame(process, stack[frame]);
		if (symbols_initialized)
			SymCleanup(process);
	}

	namespace detail
	{
		bool is_death_test_process()
		{
			// A death-test child intentionally exits before orderly engine shutdown.
			// Its parent still runs the full tracker; only this child is exempt.
			const char* p_command_line = GetCommandLineA();
			return p_command_line && std::strstr(p_command_line,
				"--kotek_internal_death_test=1") != nullptr;
		}

		void early_initialize(const void* p_module_address, bool process_owner,
			bool module_runtime)
		{
			if (is_death_test_process())
			{
				g_context.state = 3;
				return;
			}
			if (g_context.state == 2 || g_context.state == 3)
				return;
			g_context.process_owner = process_owner;
			g_context.module_runtime = module_runtime;
			if (!initialize_context(p_module_address))
			{
				const char message[] =
					"[kotek.memory] tracker initialization failed\r\n";
				write_text(message, sizeof(message) - 1);
				return;
			}

			ktkMemoryTrackerGuard guard;
			if (module_runtime)
				++g_context.registry->attached_modules;
		}

		void process_exit()
		{
			if (g_context.state == 3)
				return;
			if (g_context.state != 2)
				ExitProcess(KOTEK_DEF_MEMORY_TRACKER_LEAK_EXIT_CODE);

			ktkMemoryTrackerGuard guard;
			g_context.registry->exit_requested = 1;
			if (g_context.registry->attached_modules == 0)
				finish_and_release(false);
			else
				release_context();
		}

		void module_exit()
		{
			if (g_context.state != 2)
				return;

			ktkMemoryTrackerGuard guard;
			uint64_t module_leaks = 0;
			if (lock_registry())
			{
				HANDLE process = GetCurrentProcess();
				SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS |
					SYMOPT_LOAD_LINES);
				const BOOL symbols_initialized =
					SymInitialize(process, nullptr, TRUE);
				ktkMemoryTrackerRegistry* p_registry = g_context.registry;
				for (size_t index = 0;
					 index < KOTEK_DEF_MEMORY_TRACKER_MAX_LIVE_ALLOCATIONS;
					 ++index)
				{
					const ktkMemoryTrackerEntry& entry =
						p_registry->entries[index];
					if (entry.address && !is_tombstone(entry.address) &&
						entry.module_id == g_context.module_id &&
						!is_process_residual_stack(
							process, entry.stack, entry.stack_count))
						++module_leaks;
				}
				if (symbols_initialized)
					SymCleanup(process);
				p_registry->unloaded_module_leaks += module_leaks;
				if (p_registry->attached_modules)
					--p_registry->attached_modules;
				const bool final_module = p_registry->exit_requested &&
					p_registry->attached_modules == 0;
				unlock_registry();
				if (final_module)
				{
					finish_and_release(true);
					return;
				}
			}
			release_context();
		}
	} // namespace detail
} // namespace memory

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK

extern "C" void* __cdecl malloc(size_t size)
{
	return KUN_KOTEK KUN_KTK memory::allocate(size,
		KUN_KOTEK KUN_KTK memory::ktkMemoryAllocationKind::kMalloc);
}

extern "C" void __cdecl free(void* p_address)
{
	KUN_KOTEK KUN_KTK memory::deallocate(p_address);
}

extern "C" void* __cdecl calloc(size_t count, size_t size)
{
	return KUN_KOTEK KUN_KTK memory::allocate_zeroed(count, size);
}

extern "C" void* __cdecl realloc(void* p_address, size_t new_size)
{
	return KUN_KOTEK KUN_KTK memory::reallocate(p_address, new_size);
}

extern "C" char* __cdecl _strdup(const char* p_text)
{
	if (!p_text)
		return nullptr;
	const size_t length = std::strlen(p_text) + 1;
	char* p_result = static_cast<char*>(KUN_KOTEK KUN_KTK memory::allocate(
		length, KUN_KOTEK KUN_KTK memory::ktkMemoryAllocationKind::kStrdup));
	if (p_result)
		std::memcpy(p_result, p_text, length);
	return p_result;
}

void* operator new(size_t size)
{
	return KUN_KOTEK KUN_KTK memory::allocate_throwing(
		size, KUN_KOTEK KUN_KTK memory::ktkMemoryAllocationKind::kNew);
}

void* operator new[](size_t size)
{
	return KUN_KOTEK KUN_KTK memory::allocate_throwing(
		size, KUN_KOTEK KUN_KTK memory::ktkMemoryAllocationKind::kNewArray);
}

void* operator new(size_t size, const std::nothrow_t&) noexcept
{
	return KUN_KOTEK KUN_KTK memory::allocate(
		size, KUN_KOTEK KUN_KTK memory::ktkMemoryAllocationKind::kNew);
}

void* operator new[](size_t size, const std::nothrow_t&) noexcept
{
	return KUN_KOTEK KUN_KTK memory::allocate(
		size, KUN_KOTEK KUN_KTK memory::ktkMemoryAllocationKind::kNewArray);
}

void operator delete(void* p_address) noexcept
{
	KUN_KOTEK KUN_KTK memory::deallocate(p_address);
}

void operator delete[](void* p_address) noexcept
{
	KUN_KOTEK KUN_KTK memory::deallocate(p_address);
}

void operator delete(void* p_address, size_t) noexcept
{
	KUN_KOTEK KUN_KTK memory::deallocate(p_address);
}

void operator delete[](void* p_address, size_t) noexcept
{
	KUN_KOTEK KUN_KTK memory::deallocate(p_address);
}

#if !defined(KOTEK_USE_LEGACY_COMPILER) && \
	(!defined(KOTEK_USE_CPP_STANDARD) || KOTEK_USE_CPP_STANDARD >= 17)
void* operator new(size_t size, std::align_val_t alignment)
{
	return KUN_KOTEK KUN_KTK memory::allocate_throwing(size,
		KUN_KOTEK KUN_KTK memory::ktkMemoryAllocationKind::kAlignedNew,
		static_cast<size_t>(alignment));
}

void* operator new[](size_t size, std::align_val_t alignment)
{
	return KUN_KOTEK KUN_KTK memory::allocate_throwing(size,
		KUN_KOTEK KUN_KTK memory::ktkMemoryAllocationKind::kAlignedNewArray,
		static_cast<size_t>(alignment));
}

void* operator new(size_t size, std::align_val_t alignment,
	const std::nothrow_t&) noexcept
{
	return KUN_KOTEK KUN_KTK memory::allocate_aligned(size,
		static_cast<size_t>(alignment),
		KUN_KOTEK KUN_KTK memory::ktkMemoryAllocationKind::kAlignedNew);
}

void* operator new[](size_t size, std::align_val_t alignment,
	const std::nothrow_t&) noexcept
{
	return KUN_KOTEK KUN_KTK memory::allocate_aligned(size,
		static_cast<size_t>(alignment),
		KUN_KOTEK KUN_KTK memory::ktkMemoryAllocationKind::kAlignedNewArray);
}

void operator delete(void* p_address, std::align_val_t) noexcept
{
	KUN_KOTEK KUN_KTK memory::deallocate_aligned(p_address);
}

void operator delete[](void* p_address, std::align_val_t) noexcept
{
	KUN_KOTEK KUN_KTK memory::deallocate_aligned(p_address);
}

void operator delete(void* p_address, size_t, std::align_val_t) noexcept
{
	KUN_KOTEK KUN_KTK memory::deallocate_aligned(p_address);
}

void operator delete[](void* p_address, size_t, std::align_val_t) noexcept
{
	KUN_KOTEK KUN_KTK memory::deallocate_aligned(p_address);
}
#endif

#else

KOTEK_BEGIN_NAMESPACE_KOTEK
KOTEK_BEGIN_NAMESPACE_KTK
namespace memory
{
	ktkMemoryAllocationCounter* get_counter()
	{
		return nullptr;
	}

	uint64_t get_live_allocation_count()
	{
		return 0;
	}

	bool get_tracker_snapshot(ktkMemoryTrackerSnapshot*)
	{
		return false;
	}

	void printLeaks() {}
	void report_crash() {}

	namespace detail
	{
		void early_initialize(const void*, bool, bool) {}
		void process_exit() {}
		void module_exit() {}
	}
} // namespace memory

KOTEK_END_NAMESPACE_KTK
KOTEK_END_NAMESPACE_KOTEK

#endif
