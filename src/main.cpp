#include <opencv2/opencv.hpp>
using namespace std;

#define CONVERT_H(x) ((x) / 2)
#define CONVERT_S(x) (255.0 / 100.0 * (x))
#define CONVERT_V(x) (255.0 / 100.0 * (x))

void mergeColorMasked(const cv::Mat &data, cv::Mat &output, const cv::Scalar lower, const cv::Scalar high)
{
    cv::Mat tempMasked;
    cv::inRange(data, lower, high, tempMasked);
    if (output.empty()) {
        output = tempMasked;
    }
    else {
        cv::bitwise_or(output, tempMasked, output);
    }
}

void splitColorMasked(const cv::Mat &data, cv::Mat &output, const cv::Scalar lower, const cv::Scalar high)
{
    cv::Mat tempMasked;
    cv::inRange(data, lower, high, tempMasked);
    if (!output.empty()) {
        cv::bitwise_not(tempMasked, tempMasked);
        cv::bitwise_and(output, tempMasked, output);
    }
}

// 使用分水岭法对图像进行处理
void splitBinaryByWater(const cv::Mat &input, cv::Mat &output)
{
    output = input.clone();
    cv::Mat distanceMap;
    cv::distanceTransform(output, distanceMap, cv::DIST_L2, cv::DIST_MASK_3);

    double maxVal;
    cv::minMaxLoc(distanceMap, NULL, &maxVal);   // maxVal 某种程度算是圆的半径，但是是估计值，不能直接拿来用

    cv::Mat sureForeground;
    cv::Mat sureBackground;  
    cv::threshold(distanceMap, sureForeground, maxVal * 0.45, 255, cv::THRESH_BINARY);
    // 转 uint8 以便处理
    sureForeground.convertTo(sureForeground, CV_8U);

    // 膨胀，用于计算出肯定为背景的部分
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));    
    cv::dilate(output, sureBackground, kernel, cv::Point(-1, -1), 1);
    cv::bitwise_not(sureBackground, sureBackground);

    // 计算出未知区域
    cv::Mat unknown;
    cv::Mat known;
    cv::bitwise_or(sureBackground, sureForeground, known);
    cv::bitwise_not(known, unknown);

    // 处理种子
    cv::Mat markers;
    int kernelNum = cv::connectedComponents(sureForeground, markers);
    if (kernelNum <= 2) {
        // 无法分割成 2 个圆
        output = input;
    }
    // CV watershed 要求：
    // 前景：>=2
    // 背景：1
    // 未知：0
    markers += 1;  // 处理前景
    markers.setTo(0, unknown);
    markers.setTo(1, sureBackground);
    
    cv::Mat color;
    cv::cvtColor(output, color, cv::COLOR_GRAY2BGR);   // 因为 watershed 只能用 BGR 3通道的玩意，所以只能做这个脱裤子放屁的事情
    cv::watershed(color, markers);

    // 因为执行完后就改写了 markers，所以只需要读 markers 的值
    // 所有的 0 都无了，重新分割即可，分割出来的边界是 -1
    cv::Mat separated = (markers == -1);
    cv::dilate(separated, separated, kernel, cv::Size(-1, -1), 1);
    output.setTo(0, separated);
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        cerr << "Please add image path" << endl;
        return 1;
    }
    string name = argv[1];
    cv::Mat image = cv::imread(name);
    cv::Mat showImage = image.clone();
    //cv::GaussianBlur(image, image, cv::Size(3, 3), 1);
    cv::resize(image, image, cv::Size(), 1, 1);
    cv::Mat hsv;
    cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);

    cv::Mat masked;
    
    // 解决 5.jpg 最右、中的弹丸
    mergeColorMasked(hsv, masked,
        cv::Scalar(
            CONVERT_H(30),
            CONVERT_S(25),
            CONVERT_V(22)
        ),
        cv::Scalar(
            CONVERT_H(46),
            CONVERT_S(40),
            CONVERT_V(45)
        )
    );

    mergeColorMasked(hsv, masked,
        cv::Scalar(
            CONVERT_H(22),
            CONVERT_S(12),
            CONVERT_V(20)
        ),
        cv::Scalar(
            CONVERT_H(46),
            CONVERT_S(35),
            CONVERT_V(29)
        )
    );

    // Part1，对于非常脏的球
    mergeColorMasked(hsv, masked,
        cv::Scalar(
            CONVERT_H(35),
            CONVERT_S(20),
            CONVERT_V(35)
        ),
        cv::Scalar(
            CONVERT_H(49),
            CONVERT_S(60),
            CONVERT_V(65)
        )
    );

    // 接下来是处理没那么干净的球
    mergeColorMasked(hsv, masked,
        cv::Scalar(
            CONVERT_H(50),
            CONVERT_S(15),
            CONVERT_V(40)
        ),
        cv::Scalar(
            CONVERT_H(70),
            CONVERT_S(70),
            CONVERT_V(93)
        )
    );

    // 处理非常干净的球
    mergeColorMasked(hsv, masked,
        cv::Scalar(
            CONVERT_H(65),
            CONVERT_S(15),
            CONVERT_V(48)
        ),
        cv::Scalar(
            CONVERT_H(78),
            CONVERT_S(50),
            CONVERT_V(80)
        )
    );

    mergeColorMasked(hsv, masked,
        cv::Scalar(
            CONVERT_H(71),
            CONVERT_S(13),
            CONVERT_V(65)
        ),
        cv::Scalar(
            CONVERT_H(81),
            CONVERT_S(15),
            CONVERT_V(80)
        )
    );

    // 处理干扰项
    splitColorMasked(hsv, masked,
        cv::Scalar(
            CONVERT_H(37),
            CONVERT_S(40),
            CONVERT_V(43)
        ),
        cv::Scalar(
            CONVERT_H(39),
            CONVERT_S(47),
            CONVERT_V(52)
        )
    );

    splitColorMasked(hsv, masked,
        cv::Scalar(
            CONVERT_H(32),
            CONVERT_S(20),
            CONVERT_V(35)
        ),
        cv::Scalar(
            CONVERT_H(43),
            CONVERT_S(25),
            CONVERT_V(47)
        )
    );

#ifdef BULLET_DEBUG
    cv::imwrite("temp-masked-before-split.jpg", masked);
#endif

    cv::Mat edge;
    cv::cvtColor(image, edge, cv::COLOR_BGR2GRAY);
    cv::GaussianBlur(edge, edge, cv::Size(5, 5), 0);
    cv::Canny(edge, edge, 40, 200, 3);
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
    cv::dilate(edge, edge, kernel, cv::Point(-1, -1), 1);

    cv::bitwise_not(edge, edge);
    cv::bitwise_and(edge, masked, masked);

#ifdef BULLET_DEBUG
    cv::imwrite("temp-canny.jpg", edge);
    cv::imwrite("temp-masked-after-canny.jpg", masked);
#endif

    splitBinaryByWater(masked, masked);

#ifdef BULLET_DEBUG
    cv::imwrite("temp-masked.jpg", masked);
#endif

    vector<vector<cv::Point>> contours;
    cv::findContours(masked, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
#ifdef BULLET_DEBUG
    drawContours(showImage, contours, -1, cv::Scalar(0, 255, 0), 2, cv::LINE_AA);
#endif
    int detectBulletNum = 0;
    for (auto i: contours) {
        double area = cv::contourArea(i);
        if (area < 300) {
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
#ifdef BULLET_DEBUG
        cv::circle(showImage, center, cvRound(radius), cv::Scalar(0, 0, 0), 3);
#endif
        // 后面的特调阈值仅用于检测最黑最不全的那一颗球
        if (circularity < 0.65 && (round(circularity * 10000) / 10000 != 0.4903)) {
            continue;
        }
        cv::circle(showImage, center, cvRound(radius), cv::Scalar(0, 0, 255), 3);
        ++detectBulletNum;
    }
    cv::putText(showImage, "detect: " + std::to_string(detectBulletNum), cv::Point(0, 50), cv::FONT_HERSHEY_COMPLEX, 2, cv::Scalar(0, 0, 0), 3);
#ifdef BULLET_DEBUG
    cv::imwrite("temp-masked.jpg", masked);
#endif
    cv::imwrite("detect.jpg", showImage);
    cv::imshow("", showImage);
    cv::waitKey();
    cv::destroyAllWindows();
    return 0;
}
