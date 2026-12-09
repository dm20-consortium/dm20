#ifndef RECBUFFERQUEUE_H
#define RECBUFFERQUEUE_H

// BufferQueueクラス
// StreamをQueuingする
#include <queue>
#include <condition_variable>
#include <mutex>

using namespace std;

	struct Recipient{
		string rsu_id;
		string cloud_id;
	};

	class RecipBufferQueue {
	private:
		unsigned int capacity;
		std::queue<Recipient> rq_;
		std::mutex r_mtx_;
		std::condition_variable r_cv_;
	public:
		RecipBufferQueue(int max_queue_size_);
		void Push(const Recipient &data);
		void Pop(Recipient &data);
	};

#endif  // RECBUFFERQUEUE_H