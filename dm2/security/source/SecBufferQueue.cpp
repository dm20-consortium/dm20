#include "SecBufferQueue.h"

#include <iostream>
#include <thread>

using namespace std;


/**
 * サイズを指定する
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 * @param	size	Queueサイズ
 */

SecBufferQueue::SecBufferQueue(int size)
{
	capacity = size;
}


/**
 * データをキューイングする
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 * @param	data	データ
 */
void SecBufferQueue::Push(const send_message_vector &data) //エンキュー処理
{
	std::unique_lock<std::mutex> lk(mtx_); //
	while (q_.size() == capacity) {
		cv_.wait(lk); //要素数の変更があるまでwait
	}
	q_.push(data); //dataをキューに格納
	cv_.notify_one(); //待機中のスレッドを１つ起床
}


/**
 * キューイングしたデータを取得する
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 * @return   データ
 */
void SecBufferQueue::Pop(send_message_vector &data) //デキュー処理
{
	std::unique_lock<std::mutex> lk(mtx_); //排他処理
	while (q_.empty()) {
		cv_.wait(lk); //要素数の変更があるまでwait
	}
	data = q_.front(); //出力キューの表示
	q_.pop(); //出力したキューの削除
	cv_.notify_one(); //待機中のスレッドを１つ起床
	//return data; //出力データをリターン
}
