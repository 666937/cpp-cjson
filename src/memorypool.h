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
		// 对齐：把 used 向上取整到 16 的倍数，保证返回的指针对任何类型都合法
		constexpr std::size_t kAlign = alignof(std::max_align_t);
		std::size_t used = head ? (head->used + kAlign - 1) & ~(kAlign - 1) : 0;

		if (!head || used + size > head->capacity)//放不下（或还没有块）就开新块，注意用对齐后的 used 判断
		{
			// 超大申请按实际大小开块，防止 used 顶爆 capacity 越界
			std::size_t need = size > BlockSize ? size : BlockSize;
			auto* block = new Block;//创建
			block->data = static_cast<char*>(::malloc(need));//给数据申请空间
			block->capacity = need;//容量
			block->used = 0;//申请后为0
			block->next = head;//建立链表
			head = block;//指针移动
			used = 0;//新块的 data 来自 malloc，本身就是对齐的
		}
		void* ptr = head->data + used;//空间足够则直接移动
		head->used = used + size;//刷新所占空间（从对齐后的位置起算）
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
		auto* block = new Block;                              // 正常构造
		block->data = static_cast<char*>(::malloc(total_bytes)); // 按需开一块大的
		block->capacity = total_bytes;
		block->used = 0;
		block->next = head;
		head = block;
	}
	~JsonPool() { reset(); }
};