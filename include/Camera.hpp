#pragma once

#include "opencv2/opencv.hpp"
#include <atomic>                       // 原子操作库
#include <condition_variable>           // 引入 条件变量
#include <memory>                       // 智能指针库
#include <thread>                       // 引入 C++11 线程库

#define CAMERA_WIDTH 3840
#define CAMERA_HEIGHT 2160

class Camera {
  private:                                        //访问控制符。private：表示下面的成员 只能在类的内部访问

    cv::VideoCapture capture_;                          // 用于打开和读取视频流

    std::queue<std::shared_ptr<cv::Mat>> frame_queue_;  // 存储一系列图像帧的帧队列

    std::mutex frame_queue_mutex_;                      // 互斥锁，保护 frame_queue_，防止多个线程同时操作时出错
    std::condition_variable frame_queue_cond_;

    std::atomic_bool is_running_;                       // 标记相机是否在运行。因为它是原子变量，多个线程可以同时读写它而不会出现竞争问题。
    std::thread capture_thread_;                        // 专门启动一个采集线程，不会阻塞主线程。
    std::function<void()> capture_thread_fn_;

  public:                                       // 访问控制符，表示下面的内容是 公开接口，外部可以直接调用
    Camera();

    void start();
    void stop();

    std::shared_ptr<cv::Mat> get_frame();
};