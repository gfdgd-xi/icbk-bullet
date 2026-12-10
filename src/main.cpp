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
    cv::resize(image, image, cv::Size(), 1, 1);
    cv::Mat hsv;
    cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);

    cv::Scalar lowerGreen(
        43 / 2,
        255 / 100.0 * 20,
        255 / 100.0 * 50
    );
    cv::Scalar highGreen(
        64 / 2,
        255 / 100.0 * 60,
        255 / 100.0 * 80
    );

    cv::Mat masked;
    cv::inRange(hsv, lowerGreen, highGreen, masked);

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
        if (circularity < 0.7) {
            continue;
        }
        cv::circle(showImage, center, cvRound(radius), cv::Scalar(0, 0, 255), 3);
    }

    cv::imshow("", showImage);
    cv::waitKey();
    cv::destroyAllWindows();
    return 0;
}