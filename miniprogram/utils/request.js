// utils/request.js - 网络请求封装
const app = getApp();

/**
 * 封装微信网络请求
 */
function request(options) {
  const { url, method = 'GET', data = {}, header = {}, success, fail, complete } = options;

  // 显示加载提示
  if (options.showLoading !== false) {
    wx.showLoading({
      title: '加载中...',
      mask: true
    });
  }

  // 获取token
  const token = wx.getStorageSync('token');

  // 发起请求
  wx.request({
    url: app.globalData.serverUrl + url,
    method: method,
    data: data,
    header: {
      'Content-Type': 'application/json',
      'Authorization': token ? `Bearer ${token}` : '',
      ...header
    },
    success: (res) => {
      console.log('Request Success:', url, res);

      // 隐藏加载提示
      wx.hideLoading();

      // 处理响应
      if (res.statusCode === 200) {
        if (res.data.code === 200) {
          success && success(res.data);
        } else if (res.data.code === 401) {
          // 未授权，跳转登录
          wx.removeStorageSync('token');
          wx.redirectTo({
            url: '/pages/login/login'
          });
        } else {
          // 其他错误
          wx.showToast({
            title: res.data.message || '请求失败',
            icon: 'none'
          });
          fail && fail(res.data);
        }
      } else {
        wx.showToast({
          title: '网络错误',
          icon: 'none'
        });
        fail && fail(res);
      }
    },
    fail: (err) => {
      console.error('Request Fail:', url, err);
      wx.hideLoading();
      wx.showToast({
        title: '网络连接失败',
        icon: 'none'
      });
      fail && fail(err);
    },
    complete: complete
  });
}

/**
 * GET请求
 */
function get(url, data = {}, options = {}) {
  return request({
    url: url,
    method: 'GET',
    data: data,
    ...options
  });
}

/**
 * POST请求
 */
function post(url, data = {}, options = {}) {
  return request({
    url: url,
    method: 'POST',
    data: data,
    ...options
  });
}

/**
 * PUT请求
 */
function put(url, data = {}, options = {}) {
  return request({
    url: url,
    method: 'PUT',
    data: data,
    ...options
  });
}

/**
 * DELETE请求
 */
function del(url, data = {}, options = {}) {
  return request({
    url: url,
    method: 'DELETE',
    data: data,
    ...options
  });
}

/**
 * 上传文件
 */
function uploadFile(url, filePath, formData = {}, options = {}) {
  wx.showLoading({
    title: '上传中...',
    mask: true
  });

  const token = wx.getStorageSync('token');

  wx.uploadFile({
    url: app.globalData.serverUrl + url,
    filePath: filePath,
    name: 'file',
    formData: formData,
    header: {
      'Authorization': token ? `Bearer ${token}` : ''
    },
    success: (res) => {
      wx.hideLoading();
      const data = JSON.parse(res.data);
      if (data.code === 200) {
        options.success && options.success(data);
      } else {
        wx.showToast({
          title: data.message || '上传失败',
          icon: 'none'
        });
        options.fail && options.fail(data);
      }
    },
    fail: (err) => {
      wx.hideLoading();
      wx.showToast({
        title: '上传失败',
        icon: 'none'
      });
      options.fail && options.fail(err);
    }
  });
}

module.exports = {
  request,
  get,
  post,
  put,
  del,
  uploadFile
};
