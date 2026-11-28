#define CL_TARGET_OPENCL_VERSION 120
#include <stdio.h>
#include <stdlib.h>
#include "CL/cl.h"
#include "raylib.h"

int main() {
    // --- 1. ПРОВЕРКА OPENCL ---
    FILE* fp = fopen("src/kernel.cl", "rb");
    if (!fp) { 
        printf("ERROR: Cannot open src/kernel.cl!\n"); 
        return 1;
     }
    fseek(fp, 0, SEEK_END);
    size_t src_size = ftell(fp);
    rewind(fp);
    char* src_str = (char*)malloc(src_size + 1);
    fread(src_str, 1, src_size, fp);
    src_str[src_size] = '\0';
    fclose(fp);

    cl_platform_id platform;
    cl_device_id device;
    cl_int err = clGetPlatformIDs(1, &platform, NULL);
    
    if (err != CL_SUCCESS) {
        printf("ERROR: OpenCL platform not found (code %d)\n", err);
        return 1;
    }
    clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 1, &device, NULL);

    char gpu_name[128] = "Unknown GPU";
    clGetDeviceInfo(device, CL_DEVICE_NAME, sizeof(gpu_name), gpu_name, NULL);

    cl_context context = clCreateContext(NULL, 1, &device, NULL, NULL, NULL);
    cl_command_queue queue = clCreateCommandQueue(context, device, 0, NULL);
    cl_program program = clCreateProgramWithSource(context, 1, (const char**)&src_str, &src_size, NULL);
    clBuildProgram(program, 1, &device, NULL, NULL, NULL);
    cl_kernel kernel = clCreateKernel(program, "test_add", NULL);

    float test_val = 5.0f; // Исходное число
    cl_mem buf = clCreateBuffer(context, CL_MEM_READ_WRITE | CL_MEM_COPY_HOST_PTR, sizeof(float), &test_val, NULL);
    clSetKernelArg(kernel, 0, sizeof(cl_mem), &buf);

    size_t global_size = 1;
    clEnqueueNDRangeKernel(queue, kernel, 1, NULL, &global_size, NULL, 0, NULL, NULL);
    clEnqueueReadBuffer(queue, buf, CL_TRUE, 0, sizeof(float), &test_val, 0, NULL, NULL);

    printf("SUCCESS! GPU: %s | 5.0 + 10.0 = %.1f\n", gpu_name, test_val);

    // --- 2. ПРОВЕРКА 3D В RAYLIB ---
    InitWindow(800, 500, "OpenCL + Raylib 3D Check");
    SetTargetFPS(60);

    Camera3D camera = { 0 };
    camera.position = (Vector3){ 4.0f, 4.0f, 4.0f };
    camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        UpdateCamera(&camera, CAMERA_ORBITAL);

        BeginDrawing();
            ClearBackground(RAYWHITE);
            BeginMode3D(camera);
                DrawCube((Vector3){ 0.0f, 0.0f, 0.0f }, 1.5f, 1.5f, 1.5f, MAROON);
                DrawCubeWires((Vector3){ 0.0f, 0.0f, 0.0f }, 1.5f, 1.5f, 1.5f, BLACK);
                DrawGrid(10, 1.0f);
            EndMode3D();

            DrawText(TextFormat("GPU: %s", gpu_name), 20, 20, 20, DARKGRAY);
            DrawText(TextFormat("OpenCL Kernel Test (5 + 10): %.1f", test_val), 20, 50, 20, DARKGREEN);
        EndDrawing();
    }

    CloseWindow();
    clReleaseMemObject(buf);
    clReleaseKernel(kernel);
    clReleaseProgram(program);
    clReleaseCommandQueue(queue);
    clReleaseContext(context);
    free(src_str);
    return 0;
}
