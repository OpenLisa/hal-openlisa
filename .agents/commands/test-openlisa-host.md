# test-openlisa-host

运行 OpenLISA HAL host CTest。适合验证不依赖真实 SoC 硬件的公共逻辑，例如配置编码、参数校验和 MMIO helper。

## Command

```sh
cmake -S . -B <build-dir> -DOPENLISA_ENABLE_TESTS=ON
cmake --build <build-dir>
ctest --test-dir <build-dir> --output-on-failure
```

## Expected Result

所有 CTest 用例通过。
