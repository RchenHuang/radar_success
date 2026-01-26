#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <cv_bridge/cv_bridge.hpp>
#include <rclcpp_components/register_node_macro.hpp>
#include "MvCameraControl.h"

namespace tdt_vision {

class NodeCamera : public rclcpp::Node {
public:
    explicit NodeCamera(const rclcpp::NodeOptions & options) : Node("vision_camera_node", options) {
        // 1. 初始化海康 SDK 并枚举设备
        this->declare_parameter("exposure_time", 20000.0); // 默认3ms
        this->declare_parameter("gain", 18.0);
        MV_CC_DEVICE_INFO_LIST stDeviceList;
        memset(&stDeviceList, 0, sizeof(MV_CC_DEVICE_INFO_LIST));
        int nRet = MV_CC_EnumDevices(MV_GIGE_DEVICE | MV_USB_DEVICE, &stDeviceList);
        
        if (stDeviceList.nDeviceNum == 0) {
            RCLCPP_ERROR(this->get_logger(), "未找到任何海康相机！");
            return;
        }

        // 2. 创建句柄并打开第一台相机
        nRet = MV_CC_CreateHandle(&handle_, stDeviceList.pDeviceInfo[0]);
        nRet = MV_CC_OpenDevice(handle_);

        // 3. 设置为连续触发模式 (非硬触发)
        MV_CC_SetBoolValue(handle_, "AcquisitionFrameRateEnable", true);
    // 将帧率限制在 60Hz，这样单帧曝光时间最大可以到 16ms
        MV_CC_SetFloatValue(handle_, "AcquisitionFrameRate", 10.0); 

        // 3. 设置曝光
        MV_CC_SetEnumValue(handle_, "ExposureAuto", 0); 
        float exp_val = this->get_parameter("exposure_time").as_double();
        MV_CC_SetFloatValue(handle_, "ExposureTime", exp_val);

        // 4. 设置增益
        MV_CC_SetEnumValue(handle_, "GainAuto", 0);
        float gain_val = this->get_parameter("gain").as_double();
        // 暴力调亮：直接写入增益
        MV_CC_SetFloatValue(handle_, "Gain", gain_val);

        // 5. 开启白平衡自动 (Once 模式，纠正颜色)
        MV_CC_SetEnumValue(handle_, "BalanceWhiteAuto", 1);

        
        
        // 6. 创建 ROS 2 发布者 (话题名必须与算法节点一致，通常是 /camera_image)
        // image_pub_ = this->create_publisher<sensor_msgs::msg::Image>("/camera_image", 10);
        image_pub_ = this->create_publisher<sensor_msgs::msg::Image>(
        "camera_image", rclcpp::SensorDataQoS());
        nRet = MV_CC_RegisterImageCallBackEx(handle_, onImageCallback, this);
        // 5. 开始抓取图像
        nRet = MV_CC_StartGrabbing(handle_);
            RCLCPP_INFO(this->get_logger(), "海康相机启动成功，正在发布画面...");
        }
        // 4. 注册图像回调函数
        

    ~NodeCamera() {
        if (handle_) {
            MV_CC_StopGrabbing(handle_);
            MV_CC_CloseDevice(handle_);
            MV_CC_DestroyHandle(handle_);
        }
    }

private:
    // 回调函数：当相机产生一帧图像时自动被 SDK 调用
    static void onImageCallback(unsigned char * pData, MV_FRAME_OUT_INFO_EX* pFrameInfo, void* pUser) {
        auto node = static_cast<NodeCamera*>(pUser);
        
        // 将原始数据转为 OpenCV 格式 (假设相机输出是 BayerRG8)
        cv::Mat bayer_img(pFrameInfo->nHeight, pFrameInfo->nWidth, CV_8UC1, pData);
        cv::Mat rgb_img;
        cv::cvtColor(bayer_img, rgb_img, cv::COLOR_BayerRG2RGB);

        // 封装成 ROS 2 消息并发布
        auto msg = cv_bridge::CvImage(std_msgs::msg::Header(), "bgr8", rgb_img).toImageMsg();
        msg->header.stamp = node->now(); // 设置时间戳，这对雷达站对齐非常重要
        msg->header.frame_id = "camera_optical_frame";
        
        node->image_pub_->publish(*msg);
    }

    void* handle_ = nullptr;
    rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_pub_;
};

} // namespace tdt_vision

// 注册为可组合节点
RCLCPP_COMPONENTS_REGISTER_NODE(tdt_vision::NodeCamera)