#include <rclcpp/rclcpp.hpp>
#include <opencv4/opencv2/opencv.hpp>
#include <cv_bridge/cv_bridge.hpp>
#include <vision_interface/msg/detect_result.hpp>
#include <vision_interface/msg/match_info.hpp>

namespace tdt_radar {

class EnhancedDisplayNode : public rclcpp::Node {
public:
    explicit EnhancedDisplayNode(const rclcpp::NodeOptions& options)
        : Node("enhanced_display_node", options) {
        
        // 订阅位置和比赛信息
        detect_sub = this->create_subscription<vision_interface::msg::DetectResult>(
            "/kalman_detect", 10, std::bind(&EnhancedDisplayNode::pos_callback, this, std::placeholders::_1));
        
        match_sub = this->create_subscription<vision_interface::msg::MatchInfo>(
            "/match_info", 10, std::bind(&EnhancedDisplayNode::match_callback, this, std::placeholders::_1));

        // 初始化底图 (基于原有 debug_map 逻辑)
        map_base = cv::imread("config/RM2025.png");
        if (map_base.empty()) {
            RCLCPP_ERROR(this->get_logger(), "未能加载地图，请确认 config/RM2025.png 路径正确");
            map_base = cv::Mat::zeros(15 * 25, 28 * 25, CV_8UC3); // 默认尺寸
        } else {
            cv::resize(map_base, map_base, cv::Size(28 * 25, 15 * 25)); // 保持 25 像素/米的比例
        }

        // 定义界面布局参数
        sidebar_width = 300;
        canvas_height = map_base.rows;
        canvas_width = map_base.cols + sidebar_width;
    }

private:
    void match_callback(const vision_interface::msg::MatchInfo::SharedPtr msg) {
        this->match_info = *msg;
    }

    void pos_callback(const vision_interface::msg::DetectResult::SharedPtr msg) {
        // 创建主画布：左侧地图 + 右侧侧边栏
        cv::Mat canvas = cv::Mat::zeros(canvas_height, canvas_width, CV_8UC3);
        
        // 1. 绘制左侧实时地图
        cv::Mat map_roi = canvas(cv::Rect(0, 0, map_base.cols, map_base.rows));
        map_base.copyTo(map_roi);
        draw_map_elements(map_roi, msg);

        // 2. 绘制中间分割线
        cv::line(canvas, cv::Point(map_base.cols, 0), cv::Point(map_base.cols, canvas_height), cv::Scalar(100, 100, 100), 2);

        // 3. 绘制右侧血量仪表盘
        cv::Mat sidebar_roi = canvas(cv::Rect(map_base.cols, 0, sidebar_width, canvas_height));
        draw_sidebar(sidebar_roi);

        cv::imshow("T-DT Radar System 2025", canvas);
        cv::waitKey(1);
    }

    // 在地图上画机器人点
    void draw_map_elements(cv::Mat& map_img, const vision_interface::msg::DetectResult::SharedPtr msg) {
        for (int i = 0; i < 6; i++) {
            // 蓝方坐标处理 (原有映射逻辑)
            if (msg->blue_x[i] > 0.1) {
                cv::Point2f p(map_img.cols * msg->blue_x[i] / 28.0, map_img.rows * (15.0 - msg->blue_y[i]) / 15.0);
                cv::circle(map_img, p, 10, cv::Scalar(255, 100, 0), -1);
                cv::putText(map_img, std::to_string(i + 1), p + cv::Point2f(-5, 5), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 255, 255), 1);
            }
            // 红方坐标处理
            if (msg->red_x[i] > 0.1) {
                cv::Point2f p(map_img.cols * msg->red_x[i] / 28.0, map_img.rows * (15.0 - msg->red_y[i]) / 15.0);
                cv::circle(map_img, p, 10, cv::Scalar(0, 0, 255), -1);
                cv::putText(map_img, std::to_string(i + 1), p + cv::Point2f(-5, 5), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 255, 255), 1);
            }
        }
    }

    // 绘制右侧侧边栏
    void draw_sidebar(cv::Mat& sidebar) {
        int y_offset = 30;
        cv::putText(sidebar, "MATCH INFO", cv::Point(10, y_offset), cv::FONT_HERSHEY_DUPLEX, 0.7, cv::Scalar(255, 255, 255), 1);
        
        // 比赛时间
        y_offset += 30;
        std::string time_str = "Time: " + std::to_string(match_info.match_time) + "s";
        cv::putText(sidebar, time_str, cv::Point(10, y_offset), cv::FONT_HERSHEY_SIMPLEX, 0.6, cv::Scalar(0, 255, 255), 1);

        // 绘制红方血量 (数组前部分)
        y_offset += 40;
        cv::putText(sidebar, "RED TEAM", cv::Point(10, y_offset), cv::FONT_HERSHEY_DUPLEX, 0.6, cv::Scalar(0, 0, 255), 1);
        for (int i = 0; i < 7; i++) { // 英雄1, 工程2, 步兵345, 哨兵7
            y_offset += 25;
            draw_hp_bar(sidebar, y_offset, "R" + std::to_string(i + 1), match_info.robot_hp[i], 600); // 满血假设600
        }

        // 绘制蓝方血量 (数组后部分，索引取决于裁判系统节点实现)
        y_offset += 40;
        cv::putText(sidebar, "BLUE TEAM", cv::Point(10, y_offset), cv::FONT_HERSHEY_DUPLEX, 0.6, cv::Scalar(255, 0, 0), 1);
        for (int i = 0; i < 7; i++) {
            y_offset += 25;
            draw_hp_bar(sidebar, y_offset, "B" + std::to_string(i + 1), match_info.robot_hp[i + 8], 600);
        }
    }

    void draw_hp_bar(cv::Mat& img, int y, std::string label, int hp, int max_hp) {
        float ratio = (float)hp / (float)max_hp;
        ratio = std::max(0.0f, std::min(1.0f, ratio));

        cv::putText(img, label, cv::Point(10, y), cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(255, 255, 255), 1);
        
        // 血条背景
        cv::rectangle(img, cv::Rect(50, y - 10, 200, 10), cv::Scalar(50, 50, 50), -1);
        // 血条前景 (颜色随血量变化)
        cv::Scalar hp_color = (ratio > 0.3) ? cv::Scalar(0, 255, 0) : cv::Scalar(0, 0, 255);
        cv::rectangle(img, cv::Rect(50, y - 10, 200 * ratio, 10), hp_color, -1);
        
        cv::putText(img, std::to_string(hp), cv::Point(260, y), cv::FONT_HERSHEY_SIMPLEX, 0.4, cv::Scalar(200, 200, 200), 1);
    }

    rclcpp::Subscription<vision_interface::msg::DetectResult>::SharedPtr detect_sub;
    rclcpp::Subscription<vision_interface::msg::MatchInfo>::SharedPtr match_sub;
    vision_interface::msg::MatchInfo match_info;
    cv::Mat map_base;
    int sidebar_width, canvas_width, canvas_height;
};

} // namespace tdt_radar

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<tdt_radar::EnhancedDisplayNode>(rclcpp::NodeOptions()));
    rclcpp::shutdown();
    return 0;
}