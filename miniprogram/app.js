// app.js
App({
  globalData: {
    userInfo: null,
    elderInfo: null,
    deviceInfo: null,
    serverUrl: 'http://localhost:8080/api'
  },

  onLaunch(options) {
    console.log('App Launch', options);

    // 检查登录状态
    this.checkLoginStatus();

    // 获取设备信息
    this.getDeviceInfo();

    // 连接蓝牙
    this.connectBluetooth();
  },

  onShow() {
    console.log('App Show');
  },

  onHide() {
    console.log('App Hide');
  },

  onError(msg) {
    console.error('App Error', msg);
  },

  // 检查登录状态
  checkLoginStatus() {
    const token = wx.getStorageSync('token');
    if (!token) {
      // 跳转到登录页
      wx.redirectTo({
        url: '/pages/login/login'
      });
    }
  },

  // 获取设备信息
  getDeviceInfo() {
    const deviceInfo = wx.getSystemInfoSync();
    this.globalData.deviceInfo = deviceInfo;
    console.log('Device Info', deviceInfo);
  },

  // 连接蓝牙
  connectBluetooth() {
    const deviceId = wx.getStorageSync('deviceId');
    if (deviceId) {
      wx.openBluetoothAdapter({
        success: (res) => {
          console.log('蓝牙适配器初始化成功', res);
          this.connectToDevice(deviceId);
        },
        fail: (err) => {
          console.error('蓝牙适配器初始化失败', err);
          wx.showToast({
            title: '请开启蓝牙',
            icon: 'none'
          });
        }
      });
    }
  },

  // 连接到手环设备
  connectToDevice(deviceId) {
    wx.createBLEConnection({
      deviceId: deviceId,
      success: (res) => {
        console.log('蓝牙连接成功', res);
        this.getBLEDeviceServices(deviceId);
      },
      fail: (err) => {
        console.error('蓝牙连接失败', err);
      }
    });
  },

  // 获取设备服务
  getBLEDeviceServices(deviceId) {
    wx.getBLEDeviceServices({
      deviceId: deviceId,
      success: (res) => {
        console.log('获取服务成功', res);
        // 遍历服务，找到主服务
        res.services.forEach(service => {
          this.getBLEDeviceCharacteristics(deviceId, service.uuid);
        });
      }
    });
  },

  // 获取特征值
  getBLEDeviceCharacteristics(deviceId, serviceId) {
    wx.getBLEDeviceCharacteristics({
      deviceId: deviceId,
      serviceId: serviceId,
      success: (res) => {
        console.log('获取特征值成功', res);
        // 启用通知
        res.characteristics.forEach(char => {
          if (char.properties.notify) {
            this.notifyBLECharacteristicValue(deviceId, serviceId, char.uuid);
          }
        });
      }
    });
  },

  // 启用特征值通知
  notifyBLECharacteristicValue(deviceId, serviceId, characteristicId) {
    wx.notifyBLECharacteristicValueChange({
      deviceId: deviceId,
      serviceId: serviceId,
      characteristicId: characteristicId,
      state: true,
      success: (res) => {
        console.log('启用通知成功', res);
      }
    });
  },

  // 监听蓝牙特征值变化
  onBLECharacteristicValueChange(callback) {
    wx.onBLECharacteristicValueChange((res) => {
      console.log('收到数据', res);
      if (callback) {
        callback(res);
      }
    });
  },

  // 发送数据到蓝牙设备
  sendBLEData(deviceId, serviceId, characteristicId, data) {
    wx.writeBLECharacteristicValue({
      deviceId: deviceId,
      serviceId: serviceId,
      characteristicId: characteristicId,
      value: data,
      success: (res) => {
        console.log('发送数据成功', res);
      },
      fail: (err) => {
        console.error('发送数据失败', err);
      }
    });
  },

  // 发起HTTP请求
  request(options) {
    const { url, method = 'GET', data = {}, success, fail } = options;

    wx.request({
      url: this.globalData.serverUrl + url,
      method: method,
      data: data,
      header: {
        'content-type': 'application/json',
        'Authorization': 'Bearer ' + wx.getStorageSync('token')
      },
      success: (res) => {
        console.log('Request Success', res);
        if (res.statusCode === 200) {
          if (success) success(res.data);
        } else {
          wx.showToast({
            title: res.data.message || '请求失败',
            icon: 'none'
          });
        }
      },
      fail: (err) => {
        console.error('Request Fail', err);
        wx.showToast({
          title: '网络错误',
          icon: 'none'
        });
        if (fail) fail(err);
      }
    });
  },

  // 显示加载提示
  showLoading(title = '加载中...') {
    wx.showLoading({
      title: title,
      mask: true
    });
  },

  // 隐藏加载提示
  hideLoading() {
    wx.hideLoading();
  }
});
