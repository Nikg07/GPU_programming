__kernel void test_add(__global float* data) {
    int id = get_global_id(0);
    data[id] = data[id] + 10.0f;
}
