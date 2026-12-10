#ifndef SECBUFFERQUEUE_H
#define SECBUFFERQUEUE_H

// BufferQueueクラス
// StreamをQueuingする
#include <queue>
#include <condition_variable>
#include <mutex>

#include <linux/wireless.h>
#include "Struct.h"// send_message_vector

using namespace std;
using namespace CS;


class SecBufferQueue {
	private:
		unsigned int capacity;
		std::queue<send_message_vector> q_;
		std::mutex mtx_;
		std::condition_variable cv_;
	public:
		SecBufferQueue(int max_cs_queue_size_);
		void Push(const send_message_vector &data);
		void Pop(send_message_vector &data);
};

#endif  // GSBUFFERQUEUE_H