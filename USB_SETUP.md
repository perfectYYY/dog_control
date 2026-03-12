# USB CDC 配置步骤

## 1. 打开 CubeMX
打开 `damiao_new1.ioc` 文件

## 2. 启用 USB OTG
- 找到 **USB_OTG_FS** 
- 模式选择: **Device_Only**
- 勾选 **Active**

## 3. 配置 USB 参数
- 在 **Middleware and Software Packages** 中选择 **USB_DEVICE**
- 类选择: **Communication Device Class (Virtual Port Com)**
- 参数设置:
  - Virtual Port ID: VCP
  - USART: USART1 (或其他可用 UART)

## 4. 生成代码
点击 **Generate Code** 重新生成代码

## 5. 验证
生成后应该会看到以下新文件:
- Core/Src/usbd_cdc_if.c
- Core/Src/usbd_conf.c
- Core/Inc/usbd_cdc_if.h
