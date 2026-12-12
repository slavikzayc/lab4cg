#include "renderer.hpp"
#include <iostream>
#include <dxgi1_6.h>

namespace {
	void check(HRESULT res, const char* operation) {
		if (SUCCEEDED(res)) return;

		char status[32];
		sprintf_s(status, " (HRESULT 0x%08lX) ", static_cast<unsigned long>(res));

		throw std::runtime_error(std::string(operation) + " failed " + status);
	}

	bool enableDebugLayers() {
#if defined(_DEBUG)
		ComPtr<ID3D12Debug> debug;
		if (FAILED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) {
			return false;
		}
		debug->EnableDebugLayer();
		return true;
	}
#else
		return false;
#endif
}


void Renderer::init(HWND hwnd, size_t width, size_t height) {

	bool debugLayersEnabled = enableDebugLayers();
	std::cout << "Deubg layers " << (debugLayersEnabled ? "enabled" : "disabled") << std::endl;

	ComPtr<IDXGIFactory6> factory;

	UINT factoryFlags = enableDebugLayers ? DXGI_CREATE_FACTORY_DEBUG : 0;

	check(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)), "CreateDXGIFactory");

	ComPtr<IDXGIAdapter1> adapter;
	check(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter)), "EnumAdapterByGpuPreference");

	DXGI_ADAPTER_DESC1 description{};
	check(adapter->GetDesc1(&description), "GetDesc1");

	std::wcout << L"Adapter: " << description.Description << std::endl;

	check(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device_)), "D3D12CreateDevice");

	D3D12_COMMAND_QUEUE_DESC queueDesc{};
	queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	check(device_->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&queue_)), "CreateCommandQueue");


	check(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&cmdAllocator_)), "CreateCommandAllocator");
	check(device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, cmdAllocator_.Get(), nullptr, IID_PPV_ARGS(&cmdList_)), "CreateCommandList");
	check(cmdList_->Close(), "Close Command List");

	check(device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_)), "Create Fence Event");
	fenceEvent_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);

	if (!fenceEvent_) {
		check(HRESULT_FROM_WIN32(GetLastError()), "fence CreateEventW");
	}


	DXGI_SWAP_CHAIN_DESC1 swapChainDesc1{};
	swapChainDesc1.Width = width;
	swapChainDesc1.Height = height;
	swapChainDesc1.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc1.SampleDesc.Count = 1;
	swapChainDesc1.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc1.BufferCount = NUM_BUFFERS;
	swapChainDesc1.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

	ComPtr<IDXGISwapChain1> swapchain;
	check(factory->CreateSwapChainForHwnd(queue_.Get(), hwnd, &swapChainDesc1, nullptr, nullptr, &swapchain), "CreateSwapChaindForHwnd");
	check(swapchain.As(&swapChain_), "Query Swapchain3");


	D3D12_DESCRIPTOR_HEAP_DESC heapDesc{};
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	heapDesc.NumDescriptors = NUM_BUFFERS;
	check(device_->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&rtvHeap_)), "CreateDescriptorHeap");
	rtvStride_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = rtvHeap_->GetCPUDescriptorHandleForHeapStart();
	for (UINT i = 0; i < NUM_BUFFERS; i++) {
		check(swapChain_->GetBuffer(i, IID_PPV_ARGS(&buffers_[i])), "swapchain GetBuffer");
		device_->CreateRenderTargetView(buffers_[i].Get(), nullptr, rtvHandle);
		rtvHandle.ptr += rtvStride_;
	}

	size_ = { width, height };



}


void Renderer::render() {
	// reset cmdAllocator_ + cmdList
	check(cmdAllocator_->Reset(), "Reset Command Allocator");
	check(cmdList_->Reset(cmdAllocator_.Get(), nullptr), "Reset Command List");

	// Get current swapchain index + buffer + rtv
	UINT bufferIndex = swapChain_->GetCurrentBackBufferIndex();
	ID3D12Resource* backBuffer = buffers_[bufferIndex].Get();
	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = rtvHeap_->GetCPUDescriptorHandleForHeapStart();
	rtvHandle.ptr += bufferIndex * rtvStride_;

	// Transition backbuffer with a barrier:
	//		Type = RESOURCE_BARRIER_TRANSITION
	//		resource = backBuffer
	//		all subresources
	//		from STATE_PRESENT to STATE_RENDER_TARGET
	// put the barrier on the command list
	D3D12_RESOURCE_BARRIER barrier{};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = backBuffer;
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	cmdList_->ResourceBarrier(1, &barrier);
	
	// put clearRTV command on the cmdList
	const float clearColor[] = { 0.1f, 0.2f, 0.4f, 1.0f };
	cmdList_->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);

	// Transition backbuffer from RENDERER_TARGET to PRESENT
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	cmdList_->ResourceBarrier(1, &barrier);

	// submit command list
	check(cmdList_->Close(), "Close Command List");
	ID3D12CommandList* commandLists[] = { cmdList_.Get() };
	queue_->ExecuteCommandLists(1, commandLists);

	// present
	check(swapChain_->Present(1, 0), "Present");

	// waitForGPU
	waitForGPU();
}



void Renderer::waitForGPU() {
	UINT64 value = nextFenceValue_++;
	// queue -> signal(fence, value) + check
	check(queue_->Signal(fence_.Get(), value), "Signal Fence");
	// if fence getCompletedValue < value
	if (fence_->GetCompletedValue() < value) {
	//		fence set eventCompletion(value, fenceEvent) + check
		check(fence_->SetEventOnCompletion(value, fenceEvent_), "Set Fence Event");
	// waitforsingleobject (fenceEvent)
		if (WaitForSingleObject(fenceEvent_, INFINITE) == WAIT_FAILED) {
			check(HRESULT_FROM_WIN32(GetLastError()), "Wait For Fence");
		}
	}
}