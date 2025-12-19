# test-launch - GStreamer RTSP 服务器测试工具

## 简介

test-launch 是一个基于 GStreamer RTSP Server 的测试工具，支持通过 gst-launch 语法快速创建和部署 RTSP 流媒体服务。

## 功能特性

- 支持标准 RTSP 协议
- 支持 RTSPS (RTSP over TLS) 加密传输
- 支持自定义 gst-launch 管道
- 可配置端口和 RTCP 选项
- 支持自定义 TLS 证书或使用内置测试证书

## 依赖项

- GStreamer 1.0
- GStreamer RTSP Server 1.0
- GIO 2.0
- 编译工具：gcc, pkg-config

### 安装依赖（Ubuntu/Debian）

```bash
sudo apt-get install libgstreamer1.0-dev \
                     libgstreamer-plugins-base1.0-dev \
                     libgstrtspserver-1.0-dev \
                     gstreamer1.0-plugins-base \
                     gstreamer1.0-plugins-good \
                     gstreamer1.0-plugins-bad \
                     gstreamer1.0-plugins-ugly \
                     gstreamer1.0-libav
```

对于 H.265/HEVC 支持，x265enc 编码器在 gstreamer1.0-plugins-bad 包中。

## 编译

```bash
gcc -o test-launch test-launch.c `pkg-config --cflags --libs gstreamer-1.0 gstreamer-rtsp-server-1.0 gio-2.0`
```

或者使用 meson 构建系统：

```bash
meson build
ninja -C build
```

## 使用方法

### 基本语法

```bash
./test-launch [选项] "<gst-launch 管道>"
```

### 命令行选项

| 选项 | 简写 | 说明 | 默认值 |
|------|------|------|--------|
| `--port` | `-p` | 监听端口 | 8554 |
| `--disable-rtcp` | | 禁用 RTCP | false |
| `--enable-tls` | | 启用 RTSPS (TLS 加密) | false |
| `--cert-file` | | TLS 证书文件路径 (PEM 格式) | 使用内置测试证书 |

## 使用示例

### 1. 基本 RTSP 流（测试图像）

```bash
./test-launch "( videotestsrc ! x264enc ! rtph264pay name=pay0 pt=96 )"
```

访问：`rtsp://127.0.0.1:8554/test`

### 2. 使用自定义端口

```bash
./test-launch -p 9000 "( videotestsrc ! x264enc ! rtph264pay name=pay0 pt=96 )"
```

访问：`rtsp://127.0.0.1:9000/test`

### 3. 启用 RTSPS（使用内置测试证书）

```bash
./test-launch --enable-tls "( videotestsrc ! x264enc ! rtph264pay name=pay0 pt=96 )"
```

访问：`rtsps://127.0.0.1:8554/test`

### 4. 使用自定义证书启用 RTSPS

```bash
./test-launch --enable-tls --cert-file /path/to/server.pem "( videotestsrc ! x264enc ! rtph264pay name=pay0 pt=96 )"
```

### 5. 禁用 RTCP

```bash
./test-launch --disable-rtcp "( videotestsrc ! x264enc ! rtph264pay name=pay0 pt=96 )"
```

### 6. 音视频混合流

```bash
./test-launch "( videotestsrc ! x264enc ! rtph264pay name=pay0 pt=96 \
                 audiotestsrc ! avenc_aac ! rtpmp4apay name=pay1 pt=97 )"
```

### 7. 从摄像头推流

```bash
./test-launch "( v4l2src device=/dev/video0 ! videoconvert ! x264enc ! rtph264pay name=pay0 pt=96 )"
```

### 8. 从文件推流

```bash
./test-launch "( filesrc location=/path/to/video.mp4 ! decodebin ! videoconvert ! x264enc ! rtph264pay name=pay0 pt=96 )"
```

### 9. H.265/HEVC 编码流

```bash
./test-launch "( videotestsrc ! x265enc ! rtph265pay name=pay0 pt=96 )"
```

### 10. H.265 从摄像头推流

```bash
./test-launch "( v4l2src device=/dev/video0 ! videoconvert ! x265enc ! rtph265pay name=pay0 pt=96 )"
```

### 11. H.265 从文件推流

```bash
./test-launch "( filesrc location=/path/to/video.mp4 ! decodebin ! videoconvert ! x265enc ! rtph265pay name=pay0 pt=96 )"
```

### 12. H.265 高质量编码

```bash
./test-launch "( videotestsrc ! x265enc speed-preset=slow tune=ssim bitrate=4000 ! rtph265pay name=pay0 pt=96 )"
```

## TLS 证书配置

### 生成自签名证书

如果你需要生成自己的 TLS 证书用于测试，可以使用以下命令：

```bash
# 生成私钥和自签名证书（有效期 365 天）
openssl req -x509 -newkey rsa:2048 -keyout server.key -out server.crt -days 365 -nodes \
    -subj "/C=CN/ST=Beijing/L=Beijing/O=Test/OU=Test/CN=localhost"

# 合并证书和私钥到单个 PEM 文件
cat server.crt server.key > server.pem
```

然后使用：

```bash
./test-launch --enable-tls --cert-file server.pem "( videotestsrc ! x264enc ! rtph264pay name=pay0 pt=96 )"
```

### 证书文件格式

证书文件必须是 PEM 格式，包含以下内容：
1. 证书（BEGIN CERTIFICATE ... END CERTIFICATE）
2. 私钥（BEGIN PRIVATE KEY ... END PRIVATE KEY）

两者可以在同一个文件中。

## 客户端连接

### 使用 VLC 播放器

```bash
vlc rtsp://127.0.0.1:8554/test
# 或 RTSPS
vlc rtsps://127.0.0.1:8554/test
```

### 使用 FFplay

```bash
ffplay rtsp://127.0.0.1:8554/test
# 或 RTSPS
ffplay rtsps://127.0.0.1:8554/test
```

### 使用 GStreamer

```bash
# 自动解码（支持 H.264 和 H.265）
gst-launch-1.0 rtspsrc location=rtsp://127.0.0.1:8554/test ! decodebin ! autovideosink

# H.265 流（手动指定解码器）
gst-launch-1.0 rtspsrc location=rtsp://127.0.0.1:8554/test ! rtph265depay ! h265parse ! avdec_h265 ! autovideosink
```

### 使用 curl（查看 RTSP 信息）

```bash
curl -v rtsp://127.0.0.1:8554/test
```

## gst-launch 管道要求

管道必须包含至少一个名为 `pay0`, `pay1`, `pay2` 等的元素，这些元素代表不同的流：

- `pay0`：第一个流（通常是视频）
- `pay1`：第二个流（通常是音频）
- `pay2`：第三个流
- 依此类推...

每个 pay 元素必须是 RTP payloader（如 rtph264pay、rtph265pay、rtpmp4apay 等）。

## H.264 vs H.265 选择指南

### 编码格式对比

| 特性 | H.264 (AVC) | H.265 (HEVC) |
|------|-------------|--------------|
| 编码器 | x264enc | x265enc |
| RTP Payloader | rtph264pay | rtph265pay |
| 压缩效率 | 基准 | 比 H.264 高约 50% |
| 编码速度 | 快 | 慢（约为 H.264 的 1/5） |
| CPU 占用 | 低 | 高 |
| 兼容性 | 几乎所有设备 | 较新设备（2016年后） |
| 专利费用 | 较低 | 较高 |
| 适用场景 | 实时流、低延迟 | 录制、带宽受限 |

### 使用建议

**使用 H.264 的场景：**
- 需要广泛的设备兼容性
- 实时直播流（低延迟要求）
- CPU 资源有限
- 播放设备较老（2016年之前）

**使用 H.265 的场景：**
- 带宽受限（如移动网络）
- 需要更高画质
- 存储空间受限
- 播放设备支持 HEVC 解码
- 录制后推流（非实时编码）

### 实际性能对比示例

```bash
# 相同码率下 H.265 画质更好
./test-launch "( videotestsrc ! x265enc bitrate=2000 ! rtph265pay name=pay0 pt=96 )"
./test-launch "( videotestsrc ! x264enc bitrate=2000 ! rtph264pay name=pay0 pt=96 )"

# 相同画质下 H.265 码率更低
./test-launch "( videotestsrc ! x265enc bitrate=1000 ! rtph265pay name=pay0 pt=96 )"
./test-launch "( videotestsrc ! x264enc bitrate=2000 ! rtph264pay name=pay0 pt=96 )"
```

## 故障排除

### 问题：证书加载失败

**错误信息：** `failed to load certificate from <file>: ...`

**解决方法：**
- 确认证书文件路径正确
- 确认证书文件格式为 PEM
- 确认文件包含证书和私钥
- 检查文件权限

### 问题：端口已被占用

**错误信息：** 服务器启动失败或无法绑定端口

**解决方法：**
```bash
# 查看端口占用
sudo netstat -tulpn | grep 8554

# 或使用 lsof
sudo lsof -i :8554

# 使用其他端口
./test-launch -p 9000 "..."
```

### 问题：无法播放流

**可能原因：**
1. 防火墙阻止了连接
2. 管道配置错误
3. 缺少 GStreamer 插件

**解决方法：**
```bash
# 检查 GStreamer 插件
gst-inspect-1.0 x264enc
gst-inspect-1.0 rtph264pay

# 检查 H.265 插件
gst-inspect-1.0 x265enc
gst-inspect-1.0 rtph265pay

# 测试管道是否正常
gst-launch-1.0 videotestsrc ! x264enc ! rtph264pay ! fakesink

# 测试 H.265 管道
gst-launch-1.0 videotestsrc ! x265enc ! rtph265pay ! fakesink
```

### 问题：RTSPS 连接被拒绝

**可能原因：**
1. 客户端不信任自签名证书
2. 证书域名不匹配

**解决方法：**
- VLC：工具 > 首选项 > 输入/编解码器 > 跳过 TLS 证书验证
- FFplay：添加参数 `-rtsp_flags prefer_tcp`

## 性能优化建议

1. **使用硬件编码**：如果支持，使用硬件编码器（如 vaapih264enc、vaapih265enc、nvh264enc、nvh265enc）
2. **调整编码参数**：根据需求调整码率和编码速度
3. **TCP vs UDP**：RTSP 可以使用 TCP 或 UDP 传输，TCP 更稳定但延迟更高
4. **H.264 vs H.265 选择**：
   - **H.264 (x264enc)**：编码速度快，兼容性好，CPU 占用低，适合实时流和广泛设备支持
   - **H.265 (x265enc)**：压缩率高（比 H.264 节省约 50% 带宽），画质更好，但编码慢，CPU 占用高，适合带宽受限场景

### H.265 编码参数优化

```bash
# 快速编码（适合实时流）
./test-launch "( videotestsrc ! x265enc speed-preset=ultrafast tune=zerolatency ! rtph265pay name=pay0 pt=96 )"

# 平衡模式
./test-launch "( videotestsrc ! x265enc speed-preset=medium bitrate=2000 ! rtph265pay name=pay0 pt=96 )"

# 高质量（适合录制后推流）
./test-launch "( filesrc location=video.mp4 ! decodebin ! videoconvert ! x265enc speed-preset=slow tune=ssim bitrate=4000 ! rtph265pay name=pay0 pt=96 )"
```

## 安全注意事项

1. **内置证书仅用于测试**：生产环境务必使用正式的 TLS 证书
2. **网络安全**：考虑添加身份验证（参考 test-auth.c 示例）
3. **端口访问控制**：使用防火墙限制访问来源

## 相关示例

- `test-video.c`：包含更多功能的视频流示例，支持认证和 TLS
- `test-auth.c`：带认证的 RTSP 服务器
- `test-multicast.c`：组播流示例
- `test-record.c`：录制功能示例

## 许可证

GNU Library General Public License v2.0

## 更多信息

- GStreamer 文档：https://gstreamer.freedesktop.org/documentation/
- RTSP Server 文档：https://gstreamer.freedesktop.org/documentation/gst-rtsp-server/
- RFC 2326：RTSP 协议规范
