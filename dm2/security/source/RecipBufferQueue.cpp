#include "RecipBufferQueue.h"

#include <iostream>
#include <thread>

using namespace std;


/**
 * サイズを指定する
 *
 * @author	Ryosuke Takeuchi
 * @date		2024/10/04
 *
 * @param	size	Queueサイズ
 */

RecipBufferQueue::RecipBufferQueue(int max_queue_size_)
{
	capacity = max_queue_size_;
}

/**
 * データをキューイングする
 *
 * @author	Ryosuke Takeuchi
 * @date		2024/10/04
 *
 * @param	data	データ
 */

void RecipBufferQueue::Push(const Recipient &data) //エンキュー処理
{
	std::unique_lock<std::mutex> lk(r_mtx_); //
	while (rq_.size() == capacity) {
		r_cv_.wait(lk); //要素数の変更があるまでwait
	}
	rq_.push(data); //dataをキューに格納
	r_cv_.notify_one(); //待機中のスレッドを１つ起床
}

/**
 * キューイングしたデータを取得する
 *
 * @author	Ryosuke Takeuchi
 * @date		2024/10/04
 *
 * @return   データ
 */

void RecipBufferQueue::Pop(Recipient &data) //デキュー処理
{
	std::unique_lock<std::mutex> lk(r_mtx_); //排他処理
	while (rq_.empty()) {
		r_cv_.wait(lk); //要素数の変更があるまでwait
	}
	data = rq_.front(); //出力キューの表示
	rq_.pop(); //出力したキューの削除
	r_cv_.notify_one(); //待機中のスレッドを１つ起床
	//return data; //出力データをリターン
}
