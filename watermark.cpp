//测试代码时请将main函数中原图路径和水印图路径更改成自己准备的图片的路径

#include <opencv2/opencv.hpp>
#include <iostream>

using namespace cv;
using namespace std;

// 嵌入水印（DCT 方法）
Mat embedWatermark(const Mat& src, const Mat& watermark, float alpha = 10.0) {
    Mat srcGray;
    cvtColor(src, srcGray, COLOR_BGR2GRAY);
    srcGray.convertTo(srcGray, CV_32F);

    // DCT
    Mat dctImage;
    dct(srcGray, dctImage);

    // 调整水印大小
    Mat wmResized;
    resize(watermark, wmResized, srcGray.size());
    wmResized.convertTo(wmResized, CV_32F);

    // 嵌入
    Mat dctWithWM = dctImage + alpha * wmResized;

    // 逆 DCT
    Mat idctImage;
    idct(dctWithWM, idctImage);
    idctImage.convertTo(idctImage, CV_8U);

    // 返回彩色嵌入图
    Mat result;
    cvtColor(idctImage, result, COLOR_GRAY2BGR);
    return result;
}

// 提取水印
Mat extractWatermark(const Mat& watermarked, const Mat& original, float alpha = 10.0) {
    Mat wmGray, origGray;
    cvtColor(watermarked, wmGray, COLOR_BGR2GRAY);
    cvtColor(original, origGray, COLOR_BGR2GRAY);

    wmGray.convertTo(wmGray, CV_32F);
    origGray.convertTo(origGray, CV_32F);

    Mat dctWM, dctOrig;
    dct(wmGray, dctWM);
    dct(origGray, dctOrig);

    Mat wmExtract = (dctWM - dctOrig) / alpha;
    normalize(wmExtract, wmExtract, 0, 255, NORM_MINMAX);
    wmExtract.convertTo(wmExtract, CV_8U);

    return wmExtract;
}

// 调整对比度
Mat adjustContrast(const Mat& img, double alpha) {
    Mat newImg;
    img.convertTo(newImg, -1, alpha, 0);
    return newImg;
}

int main() {
    string origPath = "C:/Users/59387/Desktop/test.jpg";         // 原图路径
    string wmPath = "C:/Users/59387/Desktop/watermark.png";    // 水印图路径

    Mat original = imread(origPath);
    Mat watermark = imread(wmPath, IMREAD_GRAYSCALE);

    if (original.empty() || watermark.empty()) {
        cout << "无法读取图片，请检查路径！" << endl;
        return -1;
    }

    // 嵌入水印
    Mat watermarked = embedWatermark(original, watermark);
    imwrite("watermarked.png", watermarked);

    // 提取水印
    Mat extracted = extractWatermark(watermarked, original);
    imwrite("extracted.png", extracted);

    // 鲁棒性测试
    // 1. 翻转
    Mat flipped;
    flip(watermarked, flipped, 1);
    imwrite("flipped.png", flipped);
    imwrite("wm_from_flipped.png", extractWatermark(flipped, original));

    // 2. 平移
    Mat shifted = Mat::zeros(watermarked.size(), watermarked.type());
    watermarked(Rect(10, 10, watermarked.cols - 10, watermarked.rows - 10))
        .copyTo(shifted(Rect(0, 0, watermarked.cols - 10, watermarked.rows - 10)));
    imwrite("shifted.png", shifted);
    imwrite("wm_from_shifted.png", extractWatermark(shifted, original));

    // 3. 裁剪
    Mat cropped = watermarked(Rect(0, 0, watermarked.cols - 20, watermarked.rows - 20));
    Mat croppedResized;
    resize(cropped, croppedResized, watermarked.size());
    imwrite("cropped.png", croppedResized);
    imwrite("wm_from_cropped.png", extractWatermark(croppedResized, original));

    // 4. 调整对比度
    Mat contrastImg = adjustContrast(watermarked, 1.5);
    imwrite("contrast.png", contrastImg);
    imwrite("wm_from_contrast.png", extractWatermark(contrastImg, original));

    cout << "处理完成，请查看生成的图片文件。" << endl;
    return 0;
}

