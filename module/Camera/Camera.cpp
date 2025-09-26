#include "Camera.hpp"
#include <iostream>
#include <thread>

Camera::Camera() : is_running_(false)
{
    capture_.open(11, cv::CAP_V4L2);              // 打开编号为 11 的摄像头设备,使用 Linux 下的 Video4Linux2 API 来采集视频流

    capture_.set(cv::CAP_PROP_FPS, 30);             // 设置帧率FPS
    capture_.set(cv::CAP_PROP_FRAME_WIDTH, CAMERA_WIDTH);       //  设置宽
    capture_.set(cv::CAP_PROP_FRAME_HEIGHT, CAMERA_HEIGHT);     //  设置高  合在一起时3840*2160的分辨率，即4k视频

    /*
    Lambda表达式，并捕获this指针,也就是说,这个匿名函数可以访问 Camera 类的成员变量。
    作用：
    1、循环读取摄像头帧
    2、放入队列 frame_queue_ 供其他函数（比如 get_frame()）获取
    3、使用互斥锁和条件变量保证线程安全
    */
    capture_thread_fn_ = [this]() {
        try {
            while(is_running_) {

                std::unique_lock<std::mutex> lock(frame_queue_mutex_);
                frame_queue_cond_.wait(lock, [this]() { return frame_queue_.empty(); });

                std::unique_ptr<cv::Mat> frame = std::make_unique<cv::Mat>();
                capture_ >> *frame;                                                 // 从摄像头捕获一帧图像，并写入到 frame

                if(frame->empty()) {
                    break;
                }

                frame_queue_.push(std::move(frame));
                frame_queue_cond_.notify_one();
            }
        } catch(std::exception & e) {
            std::cerr << "Error: " << e.what() << std::endl;
        }
    };
}

void Camera::start()
{
    is_running_     = true;
    capture_thread_ = std::thread(capture_thread_fn_);    //开启一个新的线程capture_thread_用于采集视频，在线程中执行capture_thread_fn_函数
}

void Camera::stop()
{
    is_running_ = false;
    capture_thread_.join();
    while(!frame_queue_.empty()) {
        frame_queue_.pop();
    }
}

std::shared_ptr<cv::Mat> Camera::get_frame()
{
    std::unique_lock<std::mutex> lock(frame_queue_mutex_);
    frame_queue_cond_.wait(lock, [this]() { return !frame_queue_.empty(); });
    auto frame = frame_queue_.front();
    frame_queue_.pop();

    frame_queue_cond_.notify_one();

    return std::move(frame);
}