#include "MainMenuBuilder.h"
#include "MainWindowActions.h"

#include <QAction>
#include <QMenu>
#include <QMenuBar>
#include <QString>
#include <initializer_list>

namespace {

    void addDisabled(QMenu* menu, std::initializer_list<const char*> labels)
    {
        for (const char* label : labels) {
            auto* action = menu->addAction(QString::fromUtf8(label));
            action->setEnabled(false);
        }
    }

    void buildFileMenu(QMenuBar& bar, const MainWindowActions& actions)
    {
        auto* menu = bar.addMenu(QStringLiteral("文件(&F)"));
        addDisabled(menu, { "新建" });
        menu->addAction(actions.openRaw);
        menu->addSeparator();
        addDisabled(menu, { "保存", "另存为", "打包", "导出为" });
        menu->addSeparator();
        addDisabled(menu, { "快速导入" });

        auto* importVolume = menu->addMenu(QStringLiteral("体积导入"));
        addDisabled(importVolume, { "原始体积", "图像堆栈", "合并对象" });
        importVolume->addAction(actions.openReconstruction);
        importVolume->addAction(actions.openIncrementalReconstruction);

        addDisabled(menu, { "导入", "导出" });
        menu->addSeparator();
        addDisabled(menu, { "合并对象", "保存对象", "保存报告", "批处理" });
        menu->addSeparator();
        addDisabled(menu->addMenu(QStringLiteral("图像输出")), { "保存图像", "保存影像/图像堆栈" });

        auto* save = menu->addMenu(QStringLiteral("保存图像/影片"));
        save->addAction(actions.saveImage);
        save->addAction(actions.saveSliceStack);
    }

    void buildEditMenu(QMenuBar& bar)
    {
        auto* menu = bar.addMenu(QStringLiteral("编辑(&E)"));
        addDisabled(menu, { "撤销", "重做", "释放内存/清除撤销队列" });
        menu->addSeparator();
        addDisabled(menu, { "剪切", "复制", "粘贴", "删除" });
        menu->addSeparator();
        addDisabled(menu, { "复制可视状态", "粘贴可视状态", "复制元信息", "粘贴元信息" });
    }

    void buildObjectMenu(QMenuBar& bar)
    {
        auto* menu = bar.addMenu(QStringLiteral("对象(&O)"));
        addDisabled(menu->addMenu(QStringLiteral("对齐")), {
            "最佳拟合对齐", "3-2-1对齐", "基于特征的对齐", "按次序对齐", "RPS对齐",
            "基于几何元素的拟合", "编辑当前对齐", "简单3-2-1对齐", "简单对齐",
            "将切片图对齐到对象", "坐标系原点", "坐标系编辑器", "存储对齐", "应用对齐",
            "复制转换", "粘贴转换", "重置转换", "锁定", "解锁", "基于几何元素的最佳拟合"
            });
        addDisabled(menu, { "创建对象组", "取消对象组" });
        addDisabled(menu->addMenu(QStringLiteral("转换为")), {
            "体积", "四面体体积网格", "表面网格", "CAD", "黄金表面",
            "分析结果中的有色表面网格", "来自四面体体积网格的集成网格"
            });
        addDisabled(menu, { "属性" });
        menu->addSeparator();
        addDisabled(menu, { "旋转", "移动", "动态重命名" });
        menu->addSeparator();

        auto* volume = menu->addMenu(QStringLiteral("体积"));
        addDisabled(volume, { "拆分体积" });
        addDisabled(volume->addMenu(QStringLiteral("表面测定")), {
            "基于等值", "高级(经典)", "高级(多材料)", "固定轮廓", "编辑表面测定"
            });
        addDisabled(volume, { "删除表面测定" });
        addDisabled(volume->addMenu(QStringLiteral("体积数据")), {
            "体积数据", "创建合成体积数据", "删除体积数据", "卸载体积数据", "重新加载体积数据"
            });
        addDisabled(volume, {
            "基于特征的缩放", "手动缩放", "应用不透明映射", "FIB-SEM 修正",
            "合并和重新采样", "体积投影器"
            });

        addDisabled(menu->addMenu(QStringLiteral("体积编辑")), { "绘制数据", "选择颜色", "填充" });
    }

    void buildSelectionMenu(QMenuBar& bar, const MainWindowActions& actions)
    {
        auto* menu = bar.addMenu(QStringLiteral("选择(&S)"));
        addDisabled(menu, { "导航光标" });

        auto* crop = menu->addMenu(QStringLiteral("裁剪"));
        crop->addAction(actions.cropPlane);
        crop->addAction(actions.cropBox);

        addDisabled(menu->addMenu(QStringLiteral("选择对象(3D)")), { "矩形", "椭圆", "套索" });
        addDisabled(menu, { "绘制", "裁剪当前切片图" });
        menu->addSeparator();
        addDisabled(menu->addMenu(QStringLiteral("绘制工具")), {
            "矩形", "圆角矩形", "椭圆", "折线", "多边形套索", "折线3D", "矩形3D",
            "椭圆3D"
            });

        auto* segmentation = menu->addMenu(QStringLiteral("分割"));
        addDisabled(segmentation->addMenu(QStringLiteral("来自灰度值的ROI")), {
            "区域生长", "材料区域生长", "灰度值范围", "自适应矩形", "自适应多边形",
            "自适应线"
            });
        addDisabled(segmentation->addMenu(QStringLiteral("来自对象的ROI")), {
            "来自体积/CAD/网格的ROI", "来自裁剪对象的ROI", "来自缺陷掩模的ROI",
            "来自设计件/实物比较掩模的ROI", "来自壁厚掩模的ROI", "来自CAD选择的ROI",
            "来自几何元素的ROI"
            });
        addDisabled(segmentation, { "绘制&&分割", "绘制分割应用", "深度分割" });

        addDisabled(menu->addMenu(QStringLiteral("ROI 修正")), {
            "侵蚀/膨胀", "平滑处理", "裂纹分割", "缩放", "修正"
            });

        auto* roiOperations = menu->addMenu(QStringLiteral("ROI 运算"));
        addDisabled(roiOperations, {
            "添加ROI到ROI", "从ROI减去ROI", "拆分ROI", "清理ROI",
            "ROI与ROI相交", "合并ROI", "反转ROI", "更改ROI精度", "提取ROI",
            "重新采样ROI", "ROI渲染", "粘贴带选项的ROI"
            });
        addDisabled(roiOperations->addMenu(QStringLiteral("ROI模板")), {
            "导入ROI模型", "导出ROI模型"
            });
    }

    void buildGaugeMenu(QMenuBar& bar)
    {
        auto* menu = bar.addMenu(QStringLiteral("量具(&I)"));
        addDisabled(menu, {
            "指示器", "距离", "角度(4个点)", "角度(3个点)", "折线长度",
            "最小/最大距离", "卡尺"
            });
        addDisabled(menu->addMenu(QStringLiteral("捕捉模式")), {
            "最小", "最大", "梯度", "表面", "局部", "关"
            });
        addDisabled(menu, { "重新捕捉量具控点" });
    }

    void buildFilterMenu(QMenuBar& bar)
    {
        auto* menu = bar.addMenu(QStringLiteral("滤波器(&R)"));
        addDisabled(menu, {
            "自适应高斯", "非局部均值", "卷积", "高斯", "框", "偏差", "中值",
            "侵蚀", "膨胀"
            });
    }

    void buildCadMenu(QMenuBar& bar)
    {
        auto* menu = bar.addMenu(QStringLiteral("CAD/网格(&C)"));
        addDisabled(menu, {
            "简化表面网格", "删除孤立的分量", "翻转表面方向", "重新计算CAD网格",
            "合并表面网格对象", "变形网格", "模具修正", "补偿网格", "迭代补偿网格",
            "变形场"
            });
    }

    void buildMeasurementMenu(QMenuBar& bar, const MainWindowActions& actions)
    {
        auto* menu = bar.addMenu(QStringLiteral("测量(&M)"));
        menu->addAction(actions.openMeasurement);
        menu->addSeparator();
        addDisabled(menu->addMenu(QStringLiteral("几何元素")), {
            "自动", "点", "线", "圆", "角圆", "平面", "球体", "圆柱", "圆锥",
            "环面", "自由造型线", "自由造型表面"
            });
        addDisabled(menu->addMenu(QStringLiteral("几何管理")), {
            "定义几何元素", "显示拟合点", "隐藏拟合点", "切换拟合点可见性", "更新CM对象",
            "删除未使用的CM对象", "替换几何元素"
            });

        auto* geometryOps = menu->addMenu(QStringLiteral("几何运算"));
        addDisabled(geometryOps, {
            "相交", "对称元素", "修改尺寸", "组合", "转换", "规则元素", "投影",
            "提取最小/最大点", "提取中轴线"
            });
        addDisabled(geometryOps->addMenu(QStringLiteral("转化并导出")), {
            "来自几何元素的ROI", "来自几何元素的表面网格", "来自几何元素的 CAD",
            "将几何元素导出为表面网格", "将几何元素导出为 CAD", "保存拟合点信息"
            });

        addDisabled(menu, { "尺寸标注", "线性尺寸" });
        addDisabled(menu->addMenu(QStringLiteral("设置")), { "常规公差预设", "公差可视化设置" });
        addDisabled(menu, { "指示器" });
        addDisabled(menu->addMenu(QStringLiteral("捕捉模式")), {
            "最小", "最大", "梯度", "表面", "局部", "关"
            });
        addDisabled(menu, { "重新捕捉量具控点" });
        addDisabled(menu->addMenu(QStringLiteral("测量模板")), { "导入测量模板", "导出测量模板" });
        addDisabled(menu->addMenu(QStringLiteral("量具模板")), { "导入量具模板", "导出量具模板" });
        addDisabled(menu->addMenu(QStringLiteral("指示器模板")), { "导入指示器模板", "导出指示器模板" });
        addDisabled(menu, { "公差注解", "CM结果" });
        menu->addSeparator();
        addDisabled(menu->addMenu(QStringLiteral("形位公差")), {
            "直线度", "平面度", "圆度", "圆柱度", "圆锥度", "球度", "垂直度",
            "平行度", "倾斜度", "位置度", "同轴度", "对称度", "线轮廓度", "面轮廓度",
            "圆跳动", "全跳动"
            });
    }

    void buildAnalysisMenu(QMenuBar& bar, const MainWindowActions& actions)
    {
        auto* menu = bar.addMenu(QStringLiteral("分析(&A)"));
        menu->addAction(actions.openGapAnalysis);
        addDisabled(menu, { "注解", "实时值", "P203", "P202/P201", "设计件/实物对比" });
        addDisabled(menu->addMenu(QStringLiteral("壁厚")), { "射线法", "球体法" });
        addDisabled(menu, { "导入集成网格" });
        addDisabled(menu->addMenu(QStringLiteral("创建集成网格")), {
            "创建规则集成网格", "从几何元素中创建集成网格", "从四面体体积网格创建集成网格"
            });
        addDisabled(menu->addMenu(QStringLiteral("评估")), {
            "导入评估模板", "导出评估模板", "评估属性"
            });
        addDisabled(menu, { "更新所有分析" });
        menu->addSeparator();
        addDisabled(menu->addMenu(QStringLiteral("材料与数据")), {
            "位移", "纤维复合材料", "泡状/粉末结构", "数字体积相关计算", "灰度值",
            "数据质量", "切片图面积", "OCR"
            });

        auto* simulation = menu->addMenu(QStringLiteral("仿真"));
        addDisabled(simulation->addMenu(QStringLiteral("夹紧模拟")), {
            "夹紧模拟", "将夹紧网格放在场景中"
            });
        addDisabled(simulation, { "结构力学模拟" });
        addDisabled(simulation->addMenu(QStringLiteral("传递现象")), {
            "绝对渗透率实验", "绝对渗透率张量", "分子扩散实验", "分子扩散张量", "导热率实验",
            "导热率张量", "电导率实验", "电导率张量", "毛细管压力曲线"
            });
        addDisabled(simulation, { "电池极片对齐分析" });
    }

    void buildAnimationMenu(QMenuBar& bar)
    {
        auto* menu = bar.addMenu(QStringLiteral("动画(&N)"));
        addDisabled(menu, { "尺寸标注", "线性尺寸" });
        addDisabled(menu->addMenu(QStringLiteral("设置")), { "常规公差预设", "公差可视化设置" });
        addDisabled(menu, { "指示器" });
        addDisabled(menu->addMenu(QStringLiteral("量具")), {
            "距离", "角度(4个点)", "角度(3个点)", "折线长度", "最大/最小距离",
            "卡尺"
            });
        addDisabled(menu->addMenu(QStringLiteral("捕捉模式")), {
            "最小", "最大", "梯度", "表面", "局部", "关"
            });
        addDisabled(menu, { "重新捕捉量具控点" });
        addDisabled(menu->addMenu(QStringLiteral("测量模板")), { "导入测量模板", "导出测量模板" });
        addDisabled(menu->addMenu(QStringLiteral("量具模板")), { "导入量具模板", "导出量具模板" });
        addDisabled(menu->addMenu(QStringLiteral("指示器模板")), { "导入指示器模板", "导出指示器模板" });
        addDisabled(menu, { "公差注解", "CM结果" });
        addDisabled(menu->addMenu(QStringLiteral("形位公差")), {
            "直线度", "平面度", "圆度", "圆柱度", "圆锥度", "球度", "垂直度",
            "平行度", "倾斜度", "位置度", "同轴度", "对称度", "线轮廓度", "面轮廓度",
            "圆跳动", "全跳动"
            });
    }

    void buildToolsMenu(QMenuBar& bar)
    {
        auto* menu = bar.addMenu(QStringLiteral("工具(&T)"));
        addDisabled(menu, { "首选项" });
        addDisabled(menu->addMenu(QStringLiteral("报告")), {
            "创建报告", "打开报告", "更新报告", "删除报告", "导出PDF", "导出HTML",
            "导出默认布局", "导出特定布局", "创建书签", "书签编辑器", "保存图像",
            "保存影片/图像堆栈", "导出为Q-DAS文件"
            });
    }

    void buildWindowMenu(QMenuBar& bar)
    {
        auto* menu = bar.addMenu(QStringLiteral("窗口(&W)"));

        auto* display = menu->addMenu(QStringLiteral("显示"));
        addDisabled(display->addMenu(QStringLiteral("显示模式")), {
            "原始", "颜色", "颜色和不透明度"
            });
        addDisabled(display, { "水平/窗口模式", "厚板", "切片图步宽" });

        addDisabled(menu->addMenu(QStringLiteral("布局")), {
            "四分", "切片图靠左", "切片图靠右", "切片图靠下", "旋转", "四分，分布图",
            "非平面", "布局编辑器"
            });
        addDisabled(menu->addMenu(QStringLiteral("视图")), {
            "2D背景", "3D背景", "放大", "缩小", "体素分辨率", "设置缩放比例",
            "调整对象以适应窗口", "调整场景以适应窗口", "重置"
            });
        menu->addSeparator();
        addDisabled(menu, { "标尺" });
        addDisabled(menu->addMenu(QStringLiteral("注解")), { "排列", "最小化", "最大化", "配置" });
        addDisabled(menu, { "文本叠加层编辑器" });
        addDisabled(menu->addMenu(QStringLiteral("工具")), {
            "渲染", "光源", "摄像机", "裁剪", "自动化", "场景树", "动画", "书签"
            });
        addDisabled(menu->addMenu(QStringLiteral("工具停靠栏")), {
            "显示/隐藏右侧工具停靠栏", "显示/隐藏左侧工具停靠栏", "显示/隐藏下方工具停靠栏",
            "显示/隐藏上方工具停靠栏"
            });
        addDisabled(menu, { "重置工具" });
    }

    void buildHelpMenu(QMenuBar& bar)
    {
        auto* menu = bar.addMenu(QStringLiteral("帮助(&H)"));
        menu->menuAction()->setEnabled(false);
    }

} 

void MainMenuBuilder::build(QMenuBar& bar, const MainWindowActions& actions)
{
    buildFileMenu(bar, actions);
    buildEditMenu(bar);
    buildObjectMenu(bar);
    buildSelectionMenu(bar, actions);
    buildGaugeMenu(bar);
    buildFilterMenu(bar);
    buildCadMenu(bar);
    buildMeasurementMenu(bar, actions);
    buildAnalysisMenu(bar, actions);
    buildAnimationMenu(bar);
    buildToolsMenu(bar);
    buildWindowMenu(bar);
    buildHelpMenu(bar);
}