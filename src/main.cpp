#include <opencv2/opencv.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>  
#include <sys/time.h>
#include <iostream>

using namespace cv;

int main()
{
    // Open the video camera.
    std::string pipeline = "libcamerasrc"
        " ! video/x-raw, width=800, height=600" // camera needs to capture at a higher resolution
        " ! videoconvert"
        " ! videoscale"
        " ! video/x-raw, width=400, height=300" // can downsample the image after capturing
        " ! videoflip method=rotate-180" // remove this line if the image is upside-down
        " ! appsink drop=true max_buffers=2";
    VideoCapture cap(pipeline, CAP_GSTREAMER);
    if(!cap.isOpened()) {
        printf("Could not open camera.\n");
        return 1;
    }

    // Measure the frame rate - initialise variables
    int frame_id = 0;
    timeval start, end;
    gettimeofday(&start, NULL);

    // Convert to HSV colour space
	cvtColor(bgr_img, hsv_img, COLOR_BGR2HSV);

	// Create a control window
	namedWindow("Control", WINDOW_AUTOSIZE);
	int iLowH = 0;
	int iHighH = 179;

	int iLowS = 0;
	int iHighS = 255;

	int iLowV = 0;
	int iHighV = 255;

    	// Create trackbars in "Control" window
	createTrackbar("LowH", "Control", &iLowH, 179); //Hue (0 - 179)
	createTrackbar("HighH", "Control", &iHighH, 179);

	createTrackbar("LowS", "Control", &iLowS, 255); //Saturation (0 - 255)
	createTrackbar("HighS", "Control", &iHighS, 255);

	createTrackbar("LowV", "Control", &iLowV, 255); //Value (0 - 255)
	createTrackbar("HighV", "Control", &iHighV, 255);

    
    createTrackbar("structuring_element_size", "Control", &structuring_element_size, 10); //Value (0 - 10)
    createTrackbar("structuring_element_operation", "Control", &structuring_element_operation, 1); //Value (0 - 1)
    
	// Create the display windows
	namedWindow("Display", WINDOW_AUTOSIZE);
	// imshow("Display", bgr_img); //show the original image
	namedWindow("Thresholded", WINDOW_AUTOSIZE);

    for(;;) {
        bool is_frame_read = cap.read(frame_bgr); // read frame from camera
        if (!is_frame_read) {
            printf("Could not read a frame.\n");
            break;
        }

        // Convert to HSV colour space
	    cvtColor(frame_bgr, frame_hsv, cv::COLOR_BGR2HSV);

        //show frame
        Mat thresh_img;

		// Threshold the image
		inRange(frame_hsv, Scalar(iLowH, iLowS, iLowV), Scalar(iHighH, iHighS, iHighV), thresh_img);
        
        // generate structuring element
        if(structuring_element_operation == 0){
            morph_operation = MORPH_OPEN;
        } else {
            morph_operation = MORPH_CLOSE;
        }
        
        // Clean up the image
        Mat structuring_element = getStructuringElement(MORPH_RECT, Size(structuring_element_size + 1, structuring_element_size + 1));
        morphologyEx(thresh_img, thresh_img, morph_operation, structuring_element);

        // Calculate the centroid
        Moments m = moments(thresh_img, true);
		bool is_nonzero_pixels_detected = m.m00 > 0;
        if(is_nonzero_pixels_detected){
            double x = m.m10 / m.m00;
            double y = m.m01 / m.m00;
            printf("Centroid at (%f, %f) \n", x, y);
        } else{
            printf("Centroid not detected (no nonzero pixels) \n");
        }

        // Show the thresholded and final images
		imshow("Thresholded", thresh_img);

		imshow("Display", frame_bgr);

		// Allow openCV to process GUI events
		waitKey(100);
    }

    // Free the camera 
    cap.release();
    return 0;
}

