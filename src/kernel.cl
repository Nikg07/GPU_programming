/*--------------------------------------------------
Расчет гравитации и перемещения одного тела на GPU
код выполняется параллельно для каждого тела
--------------------------------------------------*/
__kernel void update_bodies(__global const float4* pos_in, 
                            __global float4* vel, 
                            __global float4* pos_out, 
                            const float dt, 
                            const int n) {
    int i = get_global_id(0); // уникальный адремм текущего потока, каждый поток отвечает за просчет только одного тела
    if (i >= n) return;

    float4 p_i = pos_in[i]; //вектор частицы (x y z w)
    float3 acc = (float3)(0.0f, 0.0f, 0.0f);  //вектор ускорения
    const float eps = 1.5f; // коэффицент смягчения

    for (int j = 0; j < n; j++) {
        float4 p_j = pos_in[j]; // вектор соседа
        float3 r = p_j.xyz - p_i.xyz; //вектор расстояния от нашего тела до соседнего

        float dist_sqr = r.x * r.x + r.y * r.y + r.z * r.z + eps; // квадрат расстояния
        float inv_dist = rsqrt(dist_sqr); // обратный квадратный корень 1/r
        float force = p_j.w * inv_dist * inv_dist * inv_dist; // Возведение в куб и умножение на массу соседнего тела (mj/r3)

        acc += r * force; // умножаем на вектор расстояния и прибовляем к общему ускорению a = summ ai
    }

    float4 v_i = vel[i];
    v_i.xyz += acc * dt; // расчет новой скорости по методу эйлера
    p_i.xyz += v_i.xyz * dt; // расчет новой позиции по методу эйлера

    vel[i] = v_i; // запись новой скорости тела и его координат
    pos_out[i] = p_i;
}
