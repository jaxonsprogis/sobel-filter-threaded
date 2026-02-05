#include <opencv2/opencv.hpp>
#include <iostream>
#include <pthread.h>
#include <semaphore.h>

using namespace cv;
using namespace std;

typedef struct arguments {
	cv::Mat* frame;
	int start_row;
	// uchar dest;
	int num_rows;
	int num_cols;
	

} arguments;

/*
basis
cv:mat sda

sda = to442_grayscale
	
get semaphore
do gray scale
do sobel
release semaphore
*/

static void * process_chunk(void * arguments) 
{
	int rows = arguments->num_rows;
	int cols = arguments->num_cols;
	int start_row = arguments->start_row;
	cv::Mat* frame = arguments->frame;
	cv::Mat gray(rows, cols, CV_8UC1);

	gray = to442_grayscale(frame, rows, cols, start_row);




}




static cv::Mat to442_grayscale(cv::Mat * frame, int rows, int cols, int start_row)
{
    cv::Mat gray(rows, cols, CV_8UC1);
	
    for (int y = start_row; y < (start_row + rows); y++) {
        cv::Vec3b * src = args->frame->ptr<cv::Vec3b>(y);
        uchar* dst = gray.ptr<uchar>(y - start_row);

        for (int x = 0; x < cols; ++x) {
            uchar b = src[x][0];
            uchar g = src[x][1];
            uchar r = src[x][2];

            dst[x] = static_cast<uchar>((0.2126 * r + 0.7152 * g + 0.0722 * b));
        }
    }

    return gray;
}

static cv::Mat to442_sobel(cv::Mat frame)
{
    int g_x[3][3] = {
        {-1, 0, 1},
        {-2, 0, 2},
        {-1, 0, 1}
    };

    int g_y[3][3] = {
        {1, 2, 1},
        {0, 0, 0},
        {-1, -2, -1}
    };

    cv::Mat abs_lx, lx = cv::Mat::zeros(frame.rows, frame.cols, CV_32F);
    cv::Mat abs_ly, ly = cv::Mat::zeros(frame.rows, frame.cols, CV_32F);

    for (int y = 1; y < frame.rows - 1; y++) {
        for (int x = 1; x < frame.cols - 1; x++) {
            float sum_x = 0;
            float sum_y = 0;

            for (int a = -1; a <= 1; a++) {
                uchar* rowPtr = frame.ptr<uchar>(y + a);
                for (int b = -1; b <= 1; b++) {
                    sum_x += rowPtr[x + b] * g_x[a + 1][b + 1];
                    sum_y += rowPtr[x + b] * g_y[a + 1][b + 1];
                }   
            }

            lx.at<float>(y, x) = sum_x;
            ly.at<float>(y, x) = sum_y;
        }
        
    }

    cv::convertScaleAbs(lx, abs_lx);
    cv::convertScaleAbs(ly, abs_ly);

    return abs_lx + abs_ly;
}

int main(int argc, char** argv)
{
    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " <video_file_path>\n";
        return 1;
    }

    const string videoPath = argv[1];
    cv::VideoCapture cap(videoPath);

    if (!cap.isOpened()) {
        cerr << "Error: could not open video: " << videoPath << "\n";
        return 2;
    }

    const string windowName = "Processed Video";
    cv::namedWindow(windowName, cv::WINDOW_AUTOSIZE);

    cv::Mat frame;
	arguments quad1;
	// arguments quad2;
	// arguments quad3;
	// arguments quad4;
	

    while (true) {
        if (!cap.read(frame) || frame.empty()) {
            // End of video (or read error)
            std::cout << "video over or read error\n";
            break;
        }
		quad1.frame = &frame;
		quad1.start_row = (3 * frame.rows)/4;
		quad1.num_rows = frame.rows/4;
		quad1.num_cols = frame.cols;
		// quad2.ptr = frame.ptr<cv::Vec3b>(frame.rows/4);
		// quad2.num_rows = frame.rows/4;
		// quad2.num_cols = frame.cols;
		// quad3.ptr = frame.ptr<cv::Vec3b>(frame.rows/2);
		// quad4.ptr = frame.ptr<cv::Vec3b>((3 * frame.rows)/4);

        cv::Mat gray;
        gray = to442_grayscale(&quad1);
        // cv::Mat sobel_frame = to442_sobel(gray);

        cv::imshow(windowName, gray);
        cv::waitKey(1);
    }

    cap.release();
    cv::destroyAllWindows();
    return 0;
}
