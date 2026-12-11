#include <opencv2/opencv.hpp>
using namespace std;

/*cv::Scalar inkscapeHsv2OpenCV(int h, int s, int v)
{

}*/

int main(int argc, char **argv)
{
    if (argc < 2) {
        cerr << "Please add image path" << endl;
        return 1;
    }
    string name = argv[1];
    cv::Mat image = cv::imread(name);
    cv::Mat showImage = image.clone();
    //cv::GaussianBlur(image, image, cv::Size(3, 3), 0);
    cv::resize(image, image, cv::Size(), 1, 1);
    cv::Mat hsv;
    cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);

    // Part1，对于非常脏的球
    cv::Scalar lowerGreen(
        44 / 2,
        255 / 100.0 * 20,
        255 / 100.0 * 35
    );
    cv::Scalar highGreen(
        49 / 2,
        255 / 100.0 * 60,
        255 / 100.0 * 60
    );

    cv::Mat masked;
    cv::Mat tmpMasked;
    cv::inRange(hsv, lowerGreen, highGreen, masked);

    // 接下来是处理没那么干净的球
    lowerGreen = cv::Scalar(
        50 / 2,
        255 / 100.0 * 21,
        255 / 100.0 * 40
    );
    highGreen = cv::Scalar(
        66 / 2,
        255 / 100.0 * 70,
        255 / 100.0 * 80
    );
    cv::inRange(hsv, lowerGreen, highGreen, tmpMasked);
    cv::add(masked, tmpMasked, masked);

    // 处理非常干净的球
    lowerGreen = cv::Scalar(
        65 / 2,
        255 / 100.0 * 15,
        255 / 100.0 * 55
    );
    highGreen = cv::Scalar(
        75 / 2,
        255 / 100.0 * 50,
        255 / 100.0 * 80
    );
    cv::inRange(hsv, lowerGreen, highGreen, tmpMasked);
    cv::add(masked, tmpMasked, masked);

    cv::Mat k = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
    //cv::erode(masked, masked, k, cv::Point(-1, -1), 2);
    vector<vector<cv::Point>> contours;
    cv::findContours(masked, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    for (auto i: contours) {
        double area = cv::contourArea(i);
        if (area < 50) {
            continue;
        }
        cv::Point2f center;
        float radius;
        // 利用minEnclosingCircle获取圆
        // 因为我们是先二值化了，得到的是一个实心的圆，用不了霍夫圆检测
        cv::minEnclosingCircle(i, center, radius);
        cout << "center=" << center << " radius=" << radius << endl;
        // 求圆的面积与轮廓计算得到的面积的比值，然后判断是不是完整的圆
        double circularity = area / (CV_PI * radius * radius);
        cv::circle(showImage, center, cvRound(radius), cv::Scalar(0, 0, 0), 3);
        if (circularity < 0.65) {
            continue;
        }
        cv::circle(showImage, center, cvRound(radius), cv::Scalar(0, 0, 255), 3);
    }
    cv::imwrite("temp-masked.jpg", masked);
    cv::imwrite("detect.jpg", showImage);
    cv::imshow("", showImage);
    cv::waitKey();
    cv::destroyAllWindows();
    return 0;
}