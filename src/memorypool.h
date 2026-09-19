#pragma once
#include <cstddef>
#include <cstdlib>
class JsonPool
{
	struct Block
	{
		char* data;//数据
		std::size_t capacity = 0;//总容量
		std::size_t used = 0;//已经使用的
		Block* next;//下一个块链式结构
	};
	static constexpr std::size_t BlockSize = 256 * 1024;//阀值
	Block* head = nullptr;//头结点
public:
	JsonPool() = default;
	JsonPool(const JsonPool&) = delete;
	JsonPool& operator=(const JsonPool&) = delete;
	void* allocate(std::size_t size)//申请内存
	{
		if (!head || head->used + size > head->capacity)//如果需要的内存和已经使用的或者不是头结点大于头结点容量则进行
		{
			auto* block = new Block;//创建
			block->data = static_cast<char*>(::malloc(BlockSize));//给数据申请空间
			block->capacity = BlockSize;//容量
			block->used = 0;//申请后为0
			block->next = head;//建立链表
			head = block;//指针移动
		}
		void* ptr = head->data + head->used;//空间足够则直接移动
		head->used += size;//刷新所占空间
		return ptr;
	}
	void reset()//释放空间
	{
		while (head)
		{
			auto* next = head->next;
			::free(head->data);
			delete head;
			head = next;
		}
	}
	void reserve(size_t total_bytes) {
		if (total_bytes <= BlockSize) return;  // 默认块够用，不用预分配
		// 分配一块更大的 Block 作为第一块
		size_t alloc_size = sizeof(Block) - BlockSize + total_bytes;
		Block* big = static_cast<Block*>(::operator new(alloc_size));//::operator new(alloc_size)只分配内存不调用构造函数
		big->next = head;
		head = big;
		// 注意：这里不移动 offset，让后续 allocate 从这块大 Block 里切
	}
	~JsonPool() { reset(); }
};