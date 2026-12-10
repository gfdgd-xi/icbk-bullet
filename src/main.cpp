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


    cv::imshow("", masked);
    cv::waitKey();
    cv::destroyAllWindows();
    return 0;
}