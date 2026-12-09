#pragma once
#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>
#include <array>
#include <dxgi1_6.h>


using Microsoft::WRL::ComPtr;


class Renderer {
public:
	Renderer() = default;

	Renderer(const Renderer&) = delete;
	Renderer operator=(const Renderer&) = delete;

	void init(HWND hwnd, size_t width, size_t height);
	void render();
	void waitForGPU();

private:
	static constexpr unsigned int NUM_BUFFERS = 2;

	ComPtr<ID3D12Device> device_;

	ComPtr<ID3D12CommandQueue> queue_;

	ComPtr<IDXGISwapChain3> swapChain_;

	ComPtr<ID3D12DescriptorHeap> rtvHeap_;

	UINT rtvStride_ = 0;

	std::array<ComPtr<ID3D12Resource>, NUM_BUFFERS> buffers_{};

	std::pair<size_t, size_t> size_;



	ComPtr<ID3D12CommandAllocator> cmdAllocator_;
	ComPtr<ID3D12GraphicsCommandList> cmdList_;
	ComPtr<ID3D12Fence> fence_;
	HANDLE fenceEvent_ = nullptr;
	UINT64 nextFenceValue_ = 1;


};