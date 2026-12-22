#include "Queue.h"

namespace CS{
	/******************************************
	* DM2.0通信用Queueクラス
	* 
	*******************************************/

	/**
	* @fn	Queue::Queue(int max_cs_queue_size_);
	*
	* @brief	コンストラクタ
	* 			キューサイズを定義
	*
	* @author	Nagoya University
	* @date	2018/03/12
	*
	* @param	max_cs_queue_size_	キューの最大サイズ
	*/
	template Queue<send_message_vector>::Queue(int max_cs_queue_size_);
	template Queue<csmng_message>::Queue(int max_cs_queue_size_);
	template <typename T1>
	Queue<T1>::Queue(int max_cs_queue_size_)
	{
		capacity = max_cs_queue_size_;
	}

	/**
	* @fn	void Queue::Push;
	*
	* @brief	キューイング処理
	*
	* @author	Nagoya University
	* @date	2018/03/12
	*
	* @param	data	キューへの入力データ
	*/
	template void Queue<send_message_vector>::Push(send_message_vector data);
	template void Queue<csmng_message>::Push(csmng_message data);
	template <typename T1>
	void Queue<T1>::Push(T1 data) //エンキュー処理
	{
		std::unique_lock<std::mutex> lk(mtx_);
		not_full_.wait(lk, [this]{
			return sender_stopped_ || q_.size() < capacity;
		});
		if (sender_stopped_) return;
		q_.push(std::move(data));
		not_empty_.notify_all();

	}


	/**
	* @fn	int Queue<T1>::Size()
	*
	* @brief	キューサイズ取得
	*
	* @author	Nagoya University
	* @date	2018/03/12
	*
	*/
	template int Queue<send_message_vector>::Size();
	template int Queue<csmng_message>::Size();
	template <typename T1>
	int Queue<T1>::Size()
	{
		std::unique_lock<std::mutex> lk(mtx_);
		return q_.size();
	}


	/**
	* @fn	bool Queue<T1>::Empty()
	*
	* @brief	emptyの確認
	*
	* @author	Nagoya University
	* @date	2018/03/12
	*
	* @return 要素数が0であればTrue, 0でなければFalseを返す
	*/
	template bool Queue<send_message_vector>::Empty();
	template bool Queue<csmng_message>::Empty();
	template <typename T1>
	bool Queue<T1>::Empty()
	{
		std::unique_lock<std::mutex> lk(mtx_);
		return q_.empty();
	}

	/**
	* @fn	Queue::Pop();
	*
	* @brief	デキュー処理
	*
	* @author	Nagoya University
	* @date	2018/03/12
	*
	* @return	キューデータを出力して、キューから削除する。
	*/
	template send_message_vector Queue<send_message_vector>::Pop();
	template csmng_message Queue<csmng_message>::Pop();
	template <typename T1>
	T1 Queue<T1>::Pop() //デキュー処理
	{
		std::unique_lock<std::mutex> lk(mtx_);
		not_empty_.wait(lk, [this]{
			return !q_.empty();
		});
		return PopLocked();
	}

	/**
	* @brief	送信データの到着または終了要求を待つ。
	* @param [out] data	取り出した先頭データ
	* @return	終了要求時は未送信データを取り出さずfalseを返す。
	*/
	template bool Queue<send_message_vector>::WaitPop(send_message_vector& data);
	template <typename T1>
	bool Queue<T1>::WaitPop(T1& data)
	{
		std::unique_lock<std::mutex> lk(mtx_);
		not_empty_.wait(lk, [this]{
			return sender_stopped_ || !q_.empty();
		});
		if (sender_stopped_) return false;
		data = PopLocked();
		return true;
	}

	/**
	* @brief	送信専用キューの待機を解除し、以降の投入を停止する。
	*/
	template void Queue<send_message_vector>::StopSender();
	template <typename T1>
	void Queue<T1>::StopSender()
	{
		// 待機条件の確認と同じロックで状態を変更し、待機直前の通知も取りこぼさない。
		std::lock_guard<std::mutex> lk(mtx_);
		sender_stopped_ = true;
		not_empty_.notify_all();
		not_full_.notify_all();
	}

	/**
	* @brief	送信スレッドと最後の1件を取り合って待機しないよう、判定と破棄を一括で行う。
	*/
	template void Queue<send_message_vector>::ClearIfOver(unsigned int limit);
	template <typename T1>
	void Queue<T1>::ClearIfOver(unsigned int limit)
	{
		std::lock_guard<std::mutex> lk(mtx_);
		if (q_.size() > limit) {
			std::queue<T1>().swap(q_);
			not_full_.notify_all();
		}
	}

	/** @brief mtx_を保持した状態で、空でないキューの先頭を取り出す。 */
	template <typename T1>
	T1 Queue<T1>::PopLocked()
	{
		T1 ret = std::move(q_.front());
		q_.pop();
		if(q_.empty()){
			std::queue<T1>().swap(q_);
		}
		not_full_.notify_all();
		return ret;
	}
	/**
	* @fn	T1 Queue<T1>::Front()
	*
	* @brief	キューの先頭要素を取得
	*
	* @date	2025/02/28
	*
	* @return	キューの先頭要素
	*/
	template <typename T1>
	T1 Queue<T1>::Front()
	{
		std::unique_lock<std::mutex> lk(mtx_);
		not_empty_.wait(lk, [this]{
			return !q_.empty();
		});
		return q_.front();
	}
}