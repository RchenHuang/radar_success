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
        
<<<<<<< HEAD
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
=======
        std::string img_path = "config/RM2025.png";
        map_base = cv::imread(img_path);
        if (map_base.empty()) {
            RCLCPP_WARN(this->get_logger(), "无法加载底图 %s", img_path.c_str());
            map_base = cv::Mat::zeros(15 * 25, 28 * 25, CV_8UC3);
        } else {
            cv::resize(map_base, map_base, cv::Size(28 * 25, 15 * 25));
        }

        map_w = map_base.cols;
        map_h = map_base.rows;
        ui_h = 350; // 稍微增加UI高度以适应加宽的间距
        canvas_w = map_w;
        canvas_h = map_h + ui_h;

        for(int i=0; i<6; i++) {
            blue_point[i] = cv::Point2f(0, 0); red_point[i] = cv::Point2f(0, 0);
            blue_time[i] = 0; red_time[i] = 0;
            blue_update[i] = 0; red_update[i] = 0;
        }

        kalman_sub = this->create_subscription<vision_interface::msg::DetectResult>(
            "/kalman_detect", 10, std::bind(&EnhancedDisplayNode::kalman_callback, this, std::placeholders::_1));
        
        camera_sub = this->create_subscription<vision_interface::msg::DetectResult>(
            "/resolve_result", rclcpp::SensorDataQoS(), std::bind(&EnhancedDisplayNode::camera_callback, this, std::placeholders::_1));

        match_sub = this->create_subscription<vision_interface::msg::MatchInfo>(
            "/match_info", 10, std::bind(&EnhancedDisplayNode::match_callback, this, std::placeholders::_1));

        render_timer = this->create_wall_timer(
            std::chrono::milliseconds(40), std::bind(&EnhancedDisplayNode::render_all, this));
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052
    }

private:
    void match_callback(const vision_interface::msg::MatchInfo::SharedPtr msg) {
        this->match_info = *msg;
<<<<<<< HEAD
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
=======
        if (msg->self_color == 1) this->match_info.self_color = 2;
    }

    void kalman_callback(const vision_interface::msg::DetectResult::SharedPtr msg) {
        double now = this->get_clock()->now().seconds();
        for (int i = 0; i < 6; i++) {
            if (msg->blue_x[i] * msg->blue_y[i] > 0.0001) {
                blue_point[i] = cv::Point2f(msg->blue_x[i], msg->blue_y[i]);
                blue_time[i] = now; blue_update[i] = now;
            }
            if (msg->red_x[i] * msg->red_y[i] > 0.0001) {
                red_point[i] = cv::Point2f(msg->red_x[i], msg->red_y[i]);
                red_time[i] = now; red_update[i] = now;
            }
        }
    }

    void camera_callback(const vision_interface::msg::DetectResult::SharedPtr msg) {
        double now = this->get_clock()->now().seconds();
        for (int i = 0; i < 6; i++) {
            if (msg->blue_x[i] * msg->blue_y[i] > 0.0001 && (now - blue_time[i] > 5.0)) {
                cv::Point2f p(msg->blue_x[i], msg->blue_y[i]);
                if (!match_info.self_color) { p.x = 28.0f - p.x; p.y = 15.0f - p.y; }
                blue_point[i] = p; blue_update[i] = now;
            }
            if (msg->red_x[i] * msg->red_y[i] > 0.0001 && (now - red_time[i] > 5.0)) {
                cv::Point2f p(msg->red_x[i], msg->red_y[i]);
                if (!match_info.self_color) { p.x = 28.0f - p.x; p.y = 15.0f - p.y; }
                red_point[i] = p; red_update[i] = now;
            }
        }
    }

    void draw_map_elements(cv::Mat& img) {
        double now = this->get_clock()->now().seconds();
        for (int i = 0; i < 6; i++) {
            int number = (i == 5) ? 7 : i + 1;
            if (blue_point[i].x * blue_point[i].y > 0 && (now - blue_update[i] < 0.5)) {
                cv::Point2f p(img.cols * blue_point[i].x / 28.0f, img.rows * (15.0f - blue_point[i].y) / 15.0f);
                cv::circle(img, p, 10, cv::Scalar(200, 0, 0), -1);
                cv::putText(img, std::to_string(number), p + cv::Point2f(-6, 5), 0, 0.5, cv::Scalar(255, 255, 255), 1);
            }
            if (red_point[i].x * red_point[i].y > 0 && (now - red_update[i] < 0.5)) {
                cv::Point2f p(img.cols * red_point[i].x / 28.0f, img.rows * (15.0f - red_point[i].y) / 15.0f);
                cv::circle(img, p, 10, cv::Scalar(0, 0, 200), -1);
                cv::putText(img, std::to_string(number), p + cv::Point2f(-6, 5), 0, 0.5, cv::Scalar(255, 255, 255), 1);
            }
        }
    }

    void render_all() {
        cv::Mat canvas = cv::Mat::zeros(canvas_h, canvas_w, CV_8UC3);
        cv::Scalar side_color = cv::Scalar(100, 100, 100);
        std::string side_name = "SIDE: UNKNOWN";
        if (match_info.self_color == 0) { side_color = cv::Scalar(0, 0, 255); side_name = "OUR TEAM: RED"; }
        else if (match_info.self_color == 2) { side_color = cv::Scalar(255, 0, 0); side_name = "OUR TEAM: BLUE"; }

        cv::Mat map_roi = canvas(cv::Rect(0, 0, map_w, map_h));
        map_base.copyTo(map_roi);
        cv::rectangle(map_roi, cv::Rect(0,0,map_w,map_h), side_color, 6);
        draw_map_elements(map_roi);

        cv::line(canvas, cv::Point(0, map_h), cv::Point(canvas_w, map_h), cv::Scalar(150, 150, 150), 2);
        cv::Mat ui_roi = canvas(cv::Rect(0, map_h, canvas_w, ui_h));
        
        cv::putText(ui_roi, side_name, cv::Point(20, 35), 0, 0.8, side_color, 2);
        cv::putText(ui_roi, "TIME: " + std::to_string(match_info.match_time) + "s", cv::Point(canvas_w - 200, 35), 0, 0.7, cv::Scalar(0, 255, 255), 2);

        int mid_x = canvas_w / 2;
        cv::putText(ui_roi, "RED TEAM", cv::Point(40, 75), 0, 0.6, cv::Scalar(0, 0, 255), 2);
        cv::putText(ui_roi, "BLUE TEAM", cv::Point(mid_x + 40, 75), 0, 0.6, cv::Scalar(255, 0, 0), 2);

        for(int i=0; i<8; i++) {
            // 这里定义当前循环的 max_hp
            int current_max = (i == 0) ? 2000 : (i == 7 ? 5000 : 600);
            draw_bar(ui_roi, 20, 105 + i*30, "R" + std::to_string(i+1), match_info.robot_hp[i], current_max);
            draw_bar(ui_roi, mid_x + 20, 105 + i*30, "B" + std::to_string(i+1), match_info.robot_hp[i+8], current_max);
        }
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052

        cv::imshow("T-DT Radar System 2025", canvas);
        cv::waitKey(1);
    }

<<<<<<< HEAD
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
=======
    void draw_bar(cv::Mat& img, int x, int y, std::string label, int hp, int max_hp) {
        float ratio = (float)hp / (float)(max_hp > 0 ? max_hp : 1);
        ratio = std::max(0.0f, std::min(1.0f, ratio));
        
        cv::Scalar bar_color = (ratio > 0.5) ? cv::Scalar(0, 255, 0) : (ratio > 0.25 ? cv::Scalar(0, 255, 255) : cv::Scalar(0, 0, 255));
        int b_w = 160, b_h = 14;
        cv::rectangle(img, cv::Rect(x + 45, y - 11, b_w, b_h), cv::Scalar(40, 40, 40), -1);
        cv::rectangle(img, cv::Rect(x + 45, y - 11, b_w, b_h), cv::Scalar(80, 80, 80), 1);

        if (ratio > 0) {
            int fill_w = (int)(b_w * ratio);
            cv::rectangle(img, cv::Rect(x + 45, y - 11, fill_w, b_h), bar_color, -1);
            cv::line(img, cv::Point(x + 45, y - 10), cv::Point(x + 45 + fill_w - 1, y - 10), cv::Scalar(255, 255, 255, 120), 1);
        }

        bool crit = (label.find("1") != std::string::npos || label.find("8") != std::string::npos);
        cv::putText(img, label, cv::Point(x, y + 2), 0, 0.5, crit ? cv::Scalar(255, 255, 255) : cv::Scalar(180, 180, 180), crit ? 2 : 1);
        cv::putText(img, std::to_string(hp), cv::Point(x + 45 + b_w + 10, y + 1), 0, 0.45, bar_color, 1);
    }

    rclcpp::Subscription<vision_interface::msg::DetectResult>::SharedPtr kalman_sub, camera_sub;
    rclcpp::Subscription<vision_interface::msg::MatchInfo>::SharedPtr match_sub;
    rclcpp::TimerBase::SharedPtr render_timer;
    cv::Point2f blue_point[6], red_point[6];
    double blue_time[6], red_time[6], blue_update[6], red_update[6];
    vision_interface::msg::MatchInfo match_info;
    cv::Mat map_base;
    int map_w, map_h, ui_h, canvas_w, canvas_h;
};

}
>>>>>>> bea2704674dfcea26e035419f87a866e126f9052

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<tdt_radar::EnhancedDisplayNode>(rclcpp::NodeOptions()));
    rclcpp::shutdown();
    return 0;
}