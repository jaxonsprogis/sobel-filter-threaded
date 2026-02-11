#include <opencv2/opencv.hpp>
#include <iostream>
#include <pthread.h>
#include <semaphore.h>

using namespace cv;
using namespace std;
static cv::Mat to442_grayscale(cv::Mat * frame, int rows, int cols, int start_row);
static cv::Mat to442_sobel(cv::Mat frame);
cv::Mat global_sobel;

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


typedef struct arguments {
	cv::Mat* frame;
	int start_row;
	int out_start_row;
	int out_rows;
	int in_start_row;
	int in_rows;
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

static void * process_chunk(void * args) 
{

	int out_start = ((arguments *)args)->out_start_row;
	int out_rows = ((arguments *)args)->out_rows;
	int in_start = ((arguments *)args)->in_start_row;
	int in_rows = ((arguments *)args)->in_rows;
	int cols = ((arguments *)args)->num_cols;
	cv::Mat* frame = ((arguments *)args)->frame;

	cv::Mat gray = to442_grayscale(frame, in_rows, cols, in_start);
	cv::Mat sobel = to442_sobel(gray);

	int local_y0 = out_start - in_start;
    int write_start = out_start;
    int write_end   = out_start + out_rows;

    for (int y = write_start; y < write_end; y++) {
        if (y <= 0 || y >= frame->rows - 1) continue; // can't compute true sobel at global borders
        uchar* srcRow = sobel.ptr<uchar>(local_y0 + (y - out_start));
        uchar* dstRow = global_sobel.ptr<uchar>(y);
        memcpy(dstRow, srcRow, cols);
    }
	return NULL;

}




static cv::Mat to442_grayscale(cv::Mat * frame, int rows, int cols, int start_row)
{
    cv::Mat gray(rows, cols, CV_8UC1);

    for (int y = start_row; y < (start_row + rows); y++) {
        cv::Vec3b * src = frame->ptr<cv::Vec3b>(y);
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
    cv::Mat sobel = cv::Mat::zeros(frame.rows, frame.cols, CV_32F);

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

            int magnitude = abs(sum_x) + abs(sum_y);
			if (magnitude > 255) {
				magnitude = 255;
			}
			sobel.at<uchar>(y,x) = (uchar)magnitude;
        }
        
	}

    return sobel;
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
	arguments quads[4];
	pthread_t tids[4];
	int i;
	// arguments quad2;
	// arguments quad3;
	// arguments quad4;
	

    while (true) {
        if (!cap.read(frame) || frame.empty()) {
            // End of video (or read error)
            std::cout << "video over or read error\n";
            break;
        }
		global_sobel = cv::Mat(frame.rows, frame.cols, CV_8UC1);

		int amtperquad = frame.rows /4;
		for (i = 0; i < 4; i++) {

			int out_start = i * amtperquad;
			int out_end;
			if (i == 3) {
				out_end = frame.rows;
			} else {
				out_end = (i + 1) * amtperquad;
			}
			int out_rows  = out_end - out_start;

			int in_start = max(0, out_start - 1);
			int in_end   = min(frame.rows, out_end + 1);
			int in_rows  = in_end - in_start;

			quads[i].frame = &frame;
			quads[i].out_start_row = out_start;
			quads[i].out_rows = out_rows;
			quads[i].in_start_row = in_start;
			quads[i].in_rows = in_rows;
			quads[i].num_cols = frame.cols;
			pthread_create(&tids[i], NULL, process_chunk, &quads[i]);
		}

		for (int i = 0; i < 4; i++) {
        	pthread_join(tids[i], NULL);
    	}	
		cv::imshow(windowName, global_sobel);
    	cv::waitKey(1);

       
    }

    cap.release();
    cv::destroyAllWindows();
    return 0;
}
