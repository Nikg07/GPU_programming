// --------------------------------------------------
// Расчет гравитации и перемещения одного тела на GPU
// --------------------------------------------------
__kernel void update_bodies(__global const float4* pos_in, 
                            __global float4* vel, 
                            __global float4* pos_out, 
                            const float dt, 
                            const int n) {
    int i = get_global_id(0);
    if (i >= n) return;

    float4 p_i = pos_in[i];
    float3 acc = (float3)(0.0f, 0.0f, 0.0f); 
    const float eps = 1.5f;

    for (int j = 0; j < n; j++) {
        float4 p_j = pos_in[j];
        float3 r = p_j.xyz - p_i.xyz; //вектор расстояния от нашего тела до соседнего

        float dist_sqr = r.x * r.x + r.y * r.y + r.z * r.z + eps; // квадрат расстояния
        float inv_dist = rsqrt(dist_sqr); // обратный квадратный корень 1/r
        float force = p_j.w * inv_dist * inv_dist * inv_dist; // Возведение в куб и умножение на массу соседнего тела

        acc += r * force; // умножаем на вектор расстояния и прибовляем к общему ускорению a = summ ai
    }

    float4 v_i = vel[i];
    v_i.xyz += acc * dt; // расчет новой скорости
    p_i.xyz += v_i.xyz * dt; // расчет новой позиции

    vel[i] = v_i;
    pos_out[i] = p_i;
}
