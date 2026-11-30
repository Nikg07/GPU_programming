#define CL_TARGET_OPENCL_VERSION 120
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "CL/cl.h"
#include "raylib.h"
#include "raymath.h"

#define N 20000
#define STEPS 50
#define DT_BENCH 0.005f // шаг веремнеи для теста
#define DT_SIM 0.0008f // шаг времени для плавной анимации

// --------------------------------------------------
// Генерация начального положения тел и черной дыры
// --------------------------------------------------
void init_space(float* pos, float* vel, int n) {
    pos[0 + 0] = 0.0f; pos[0 + 1] = 0.0f; pos[0 + 2] = 0.0f; pos[0 + 3] = 8000.0f; // тело в начале координат с массой 8000
    vel[0 + 0] = 0.0f; vel[0 + 1] = 0.0f; vel[0 + 2] = 0.0f; vel[0 + 3] = 0.0f; // нет скорости

    for (int i = 1; i < n; i++) {
        float angle = ((float)rand() / RAND_MAX) * 2.0f * PI; // случайный угол расположения звезды в окружности от 0 до 2п
        float radius = 6.0f + ((float)rand() / RAND_MAX) * 45.0f; // случайное удаление от центра от 6 до 51 единицы
        float height = (((float)rand() / RAND_MAX) - 0.5f) * 4.0f; // небольшое случайное отклонение по высоте от -1 до 1 чтобы диск галактики был обьемным
        float speed = sqrtf(8000.0f / radius) * 0.92f;  // Формула первой космической скорости, заставляет тело лететь по орбите а не паать в черную дыру

        pos[i * 4 + 0] = cosf(angle) * radius; // перевод полярных в декартовые координата x
        pos[i * 4 + 1] = height; // координата y 
        pos[i * 4 + 2] = sinf(angle) * radius; // декатротовавая z
        pos[i * 4 + 3] = 1.0f; // у всех масса 1

        vel[i * 4 + 0] = -sinf(angle) * speed; // разворачиваем вектор скорости на 90 градусов внутрь по касательной диска
        vel[i * 4 + 1] = 0.0f;
        vel[i * 4 + 2] = cosf(angle) * speed;
        vel[i * 4 + 3] = 0.0f; // выравнивание до 4 чисел
    }
}
// --------------------------------------------------
// Расчет одного шага гравитации на CPU
// --------------------------------------------------
void step_cpu(const float* pos_in, float* vel, float* pos_out, int n, float dt) {
    const float eps = 1.5f;

    for (int i = 0; i < n; i++) {
        float px = pos_in[i * 4 + 0];
        float py = pos_in[i * 4 + 1];
        float pz = pos_in[i * 4 + 2];
        float pm = pos_in[i * 4 + 3];
        float ax = 0.0f, ay = 0.0f, az = 0.0f; 

        for (int j = 0; j < n; j++) {
            float dx = pos_in[j * 4 + 0] - px;
            float dy = pos_in[j * 4 + 1] - py;
            float dz = pos_in[j * 4 + 2] - pz;

            float dist_sqr = dx * dx + dy * dy + dz * dz + eps;
            float inv_dist = 1.0f / sqrtf(dist_sqr);
            float force = pos_in[j * 4 + 3] * inv_dist * inv_dist * inv_dist;

            ax += dx * force;
            ay += dy * force;
            az += dz * force;
        }

        vel[i * 4 + 0] += ax * dt;
        vel[i * 4 + 1] += ay * dt;
        vel[i * 4 + 2] += az * dt;

        pos_out[i * 4 + 0] = px + vel[i * 4 + 0] * dt;
        pos_out[i * 4 + 1] = py + vel[i * 4 + 1] * dt;
        pos_out[i * 4 + 2] = pz + vel[i * 4 + 2] * dt;
        pos_out[i * 4 + 3] = pm;
    }
}

// --------------------------------------------------
// Управление 3D-камерой
// --------------------------------------------------
void update_blender_camera(Camera3D* cam) {
    Vector3 offset = Vector3Subtract(cam->position, cam->target);// вектор от точки куда смотрит камера до самоц камеры
    float distance = Vector3Length(offset); // расстояние до центра вращенич


    // обработка колесика мышки приближает или отдаляет камеру
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        distance -= wheel * (distance * 0.12f);
        if (distance < 5.0f) distance = 5.0f;
        if (distance > 350.0f) distance = 350.0f;
        offset = Vector3Scale(Vector3Normalize(offset), distance);
        cam->position = Vector3Add(cam->target, offset);
    }
// shift + колесико строит локальные векторы камеры вправо и вверх черех векторное поизведение и сдвигает одновременно с точкой взгляда
    if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
        Vector2 delta = GetMouseDelta();

        if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) {
            Vector3 forward = Vector3Normalize(Vector3Subtract(cam->target, cam->position));
            Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, cam->up));
            Vector3 up = Vector3CrossProduct(right, forward);

            float pan_speed = distance * 0.0015f;
            Vector3 move = Vector3Add(Vector3Scale(right, -delta.x * pan_speed), Vector3Scale(up, delta.y * pan_speed));
            cam->position = Vector3Add(cam->position, move);
            cam->target = Vector3Add(cam->target, move);
        } else { // если зажато только колесико то вращает вектор вокруг точки взгляда
            float rot_speed = 0.006f;
            float yaw = -delta.x * rot_speed;
            float pitch = delta.y * rot_speed;

            offset = Vector3RotateByAxisAngle(offset, (Vector3){ 0.0f, 1.0f, 0.0f }, yaw);

            Vector3 right = Vector3Normalize(Vector3CrossProduct(offset, (Vector3){ 0.0f, 1.0f, 0.0f }));
            Vector3 new_offset = Vector3RotateByAxisAngle(offset, right, pitch);

            float angle_to_up = Vector3Angle(new_offset, (Vector3){ 0.0f, 1.0f, 0.0f });
            if (angle_to_up > 0.1f && angle_to_up < PI - 0.1f) {
                offset = new_offset;
            }
            cam->position = Vector3Add(cam->target, offset);
        }
    }
}

// --------------------------------------------------
// Отрисовка координатной сетки и осей X, Y, Z
// --------------------------------------------------
void draw_coordinate_axes() {
    DrawGrid(20, 10.0f);
    DrawLine3D((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){ 25.0f, 0.0f, 0.0f }, RED);
    DrawLine3D((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){ 0.0f, 25.0f, 0.0f }, GREEN);
    DrawLine3D((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){ 0.0f, 0.0f, 25.0f }, BLUE);
}

int main() {
    // --------------------------------------------------
    // Выделение памяти и подготовка массивов данных
    // --------------------------------------------------
    size_t bytes = N * 4 * sizeof(float); // размер одного массива
    float* cpu_pos_in = (float*)malloc(bytes);
    float* cpu_pos_out = (float*)malloc(bytes);
    float* cpu_vel = (float*)malloc(bytes);
    float* gpu_pos = (float*)malloc(bytes);
    float* gpu_vel = (float*)malloc(bytes);

    init_space(gpu_pos, gpu_vel, N); // генерирует галактику и копирует начальные данные в массивы cpu
    for (int i = 0; i < N * 4; i++) {
        cpu_pos_in[i] = gpu_pos[i];
        cpu_vel[i] = gpu_vel[i];
    }

    // --------------------------------------------------
    // Инициализация окна и OpenCL
    // --------------------------------------------------
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(1280, 720, "Body Gravity Simulation");
    SetTargetFPS(60);

    FILE* fp = fopen("src/kernel.cl", "rb"); // считывает текст ядра в строку src_str
    if (!fp) return 1;
    fseek(fp, 0, SEEK_END);
    size_t src_size = ftell(fp);
    rewind(fp);
    char* src_str = (char*)malloc(src_size + 1);
    fread(src_str, 1, src_size, fp);
    src_str[src_size] = '\0';
    fclose(fp);

    cl_platform_id platform;
    cl_device_id device;
    clGetPlatformIDs(1, &platform, NULL);
    clGetDeviceIDs(platform, CL_DEVICE_TYPE_GPU, 1, &device, NULL); // находит видеокарту

    cl_context context = clCreateContext(NULL, 1, &device, NULL, NULL, NULL);
    cl_command_queue queue = clCreateCommandQueue(context, device, 0, NULL); // создает очкередьь команд 
    cl_program program = clCreateProgramWithSource(context, 1, (const char**)&src_str, &src_size, NULL);
    clBuildProgram(program, 1, &device, NULL, NULL, NULL);
    cl_kernel kernel = clCreateKernel(program, "update_bodies", NULL); // компилирует код для видеокарты
 
    // выделяем память на видеокарте и копируем стартовые позиции и скорости 
    cl_mem d_pos_in = clCreateBuffer(context, CL_MEM_READ_WRITE | CL_MEM_COPY_HOST_PTR, bytes, gpu_pos, NULL);
    cl_mem d_pos_out = clCreateBuffer(context, CL_MEM_READ_WRITE, bytes, NULL, NULL);
    cl_mem d_vel = clCreateBuffer(context, CL_MEM_READ_WRITE | CL_MEM_COPY_HOST_PTR, bytes, gpu_vel, NULL);

    float dt_bench = DT_BENCH;
    float dt_sim = DT_SIM;
    int n = N;
    size_t global_size = N;

    // неизменные аргументы ядра 
    clSetKernelArg(kernel, 1, sizeof(cl_mem), &d_vel); 
    clSetKernelArg(kernel, 3, sizeof(float), &dt_bench);
    clSetKernelArg(kernel, 4, sizeof(int), &n);

    // --------------------------------------------------
    // Этап 1: Подсчет времени на CPU
    // --------------------------------------------------
    BeginDrawing();
        ClearBackground(BLACK);
        DrawText(TextFormat("Calculating %d steps on CPU...", STEPS), 50, 50, 24, WHITE);
    EndDrawing();

    double start_cpu = GetTime(); // время старта
    for (int s = 0; s < STEPS; s++) {
        step_cpu(cpu_pos_in, cpu_vel, cpu_pos_out, N, DT_BENCH);
        // меняет местами входной и выходной массив позиций
        float* tmp = cpu_pos_in;
        cpu_pos_in = cpu_pos_out;
        cpu_pos_out = tmp;
    }
    double time_cpu = GetTime() - start_cpu; // затраченное время

    // --------------------------------------------------
    // Этап 2: Подсчет времени на GPU
    // --------------------------------------------------
    BeginDrawing();
        ClearBackground(BLACK);
        DrawText(TextFormat("CPU Time (%d steps): %.4f sec", STEPS, time_cpu), 50, 50, 24, WHITE);
        DrawText(TextFormat("Calculating %d steps on GPU...", STEPS), 50, 90, 24, WHITE);
    EndDrawing();

    double start_gpu = GetTime();
    for (int s = 0; s < STEPS; s++) {
        clSetKernelArg(kernel, 0, sizeof(cl_mem), &d_pos_in);
        clSetKernelArg(kernel, 2, sizeof(cl_mem), &d_pos_out);
        clEnqueueNDRangeKernel(queue, kernel, 1, NULL, &global_size, NULL, 0, NULL, NULL);

        cl_mem tmp = d_pos_in;
        d_pos_in = d_pos_out;
        d_pos_out = tmp;
    }
    clFinish(queue); // заставляет процессор ждать выполнения всех задач в очереди видеокарты
    double time_gpu = GetTime() - start_gpu;

    // --------------------------------------------------
    // Этап 3: Ожидание нажатия SPACE
    // --------------------------------------------------
    while (!WindowShouldClose() && !IsKeyPressed(KEY_SPACE)) {
        BeginDrawing();
            ClearBackground(BLACK);
            DrawText(TextFormat("Bodies: %d | Steps: %d", N, STEPS), 50, 50, 24, GRAY);
            DrawText(TextFormat("CPU Time: %.4f sec", time_cpu), 50, 100, 28, WHITE);
            DrawText(TextFormat("GPU Time: %.4f sec", time_gpu), 50, 140, 28, WHITE);
            DrawText(TextFormat("Speedup:  %.2fx", time_cpu / time_gpu), 50, 180, 28, WHITE);
            DrawText("Press SPACE to start 3D simulation", 50, 260, 26, LIGHTGRAY);
        EndDrawing();
    }

    // --------------------------------------------------
    // Этап 4: 3D-симуляция космоса
    // --------------------------------------------------
    clSetKernelArg(kernel, 3, sizeof(float), &dt_sim); // другой шаг времени для более плавной картинки

    Camera3D camera = { 0 };
    camera.position = (Vector3){ 0.0f, 55.0f, 85.0f };
    camera.target = (Vector3){ 0.0f, 0.0f, 0.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    while (!WindowShouldClose()) {
        update_blender_camera(&camera);
// Один шаг 
        clSetKernelArg(kernel, 0, sizeof(cl_mem), &d_pos_in);
        clSetKernelArg(kernel, 2, sizeof(cl_mem), &d_pos_out);
        clEnqueueNDRangeKernel(queue, kernel, 1, NULL, &global_size, NULL, 0, NULL, NULL);
        clEnqueueReadBuffer(queue, d_pos_out, CL_TRUE, 0, bytes, gpu_pos, 0, NULL, NULL);
        cl_mem tmp = d_pos_in;
        d_pos_in = d_pos_out;
        d_pos_out = tmp;
        
        BeginDrawing();
        ClearBackground(BLACK);
        BeginMode3D(camera);
        draw_coordinate_axes();
        Vector3 bh_pos = { gpu_pos[0 + 0], gpu_pos[0 + 1], gpu_pos[0 + 2] };
        DrawSphere(bh_pos, 1.8f, DARKGRAY);
        DrawSphereWires(bh_pos, 1.82f, 16, 16, WHITE);
        for (int i = 1; i < N; i++) {
            DrawPoint3D((Vector3){ gpu_pos[i * 4 + 0], gpu_pos[i * 4 + 1], gpu_pos[i * 4 + 2] }, WHITE);
        }
        EndMode3D();
    DrawFPS(10, 10);
    DrawText("Axes: X (Red) | Y (Green) | Z (Blue)", 10, 35, 18, LIGHTGRAY);
    DrawText("MMB: Orbit | Shift+MMB: Pan | Wheel: Zoom", 10, 60, 18, GRAY);
    EndDrawing();
    }
// --------------------------------------------------
// Освобождение памяти и закрытие ресурсов
// --------------------------------------------------
CloseWindow();
clReleaseMemObject(d_pos_in);
clReleaseMemObject(d_pos_out);
clReleaseMemObject(d_vel);
clReleaseKernel(kernel);
clReleaseProgram(program);
clReleaseCommandQueue(queue);
clReleaseContext(context);
free(cpu_pos_in);
free(cpu_pos_out);
free(cpu_vel);
free(gpu_pos);
free(gpu_vel);
free(src_str);
return 0;
}
