# RM 17mm弹丸demo

测试集：`res/?.jpg`  

## 使用方法

编译：  
```bash
mkdir build
cd build
cmake -DCMAKE_BUILD_TYPE=Release ..   
# 如需查看 Debug 信息则需 -DCMAKE_BUILD_TYPE=Debug
make -j$(nproc)
```

运行：
```bash
./bullet xxx.jpg
# eg
./bullet ../res/1.jpg
```

## 整体实现思路

```
颜色筛选（筛选青色弹丸）
        |
Canny边框筛选，去除颜色变化较大的边框
去除周围环境干扰
        |
Watershed 分水岭法拆分相邻圆
        |
findContours识别边框
        |
minEnclosingCircle确定圆
```

## 演示截图

![](screenshots/1.jpg)  
![](screenshots/2.jpg)  
![](screenshots/3.jpg)  
![](screenshots/4.jpg)  
![](screenshots/5.jpg)  

## 设计思路

因为弹丸与周边环境颜色区别较大，所以很容易想到使用颜色进行区分  
我使用inkscape来获取参考图片的HSV值，而OpenCV和inkscape用于表示HSV值的方法不一样，为了方便计算和调试HSV的数值，写了3个宏`CONVERT_X`，用于将Inkscape的值转为OpenCV能识别的值  
通过颜色筛选获得单色图后，就很容易可以想到使用findContours->minEnclosingCircle的方法用于筛选圆  
在仅做上面实现的情况下，通过调整颜色参数，已经可以实现识别5张图的大部分子弹了（子弹不能相贴）  

但因为图中的较多子弹是相邻的，findContours会将其整体认成一个大圆然后排除，所以需要使用一些方法进行排除  
一开始尝试过霍夫圆等方法，依旧不行，直到查询到分水岭法，通过设定已知前景区、已知背景区和未知区并使用灰度图进行分水岭操作拆分相邻图形的方法，拆分相邻的图形，通过此方法成功解决大部分的相连图形  

最后发现因为球的颜色跨度很大，会将一部分背景也认成球导致findContours异常，所以引入了Canny，通过挖除掉颜色剧烈变化的部分（一般是球与背景交界处），避免findContours与背景相连  

## AI 使用情况

在本次开发过程中，ai只做OpenCV API查询与生成API的使用样例代码  
参考资料较多，不便一一收集  

部分参考资料：  
![浏览历史](screenshots/history.jpg)  
![浏览历史](screenshots/history2.jpg)  