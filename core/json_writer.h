// ============================================================================
// 文件：json_writer.h
// 作用：一个“只有头文件、无需 .cpp”的轻量 JSON 美化输出工具（header-only）。
//       Qt 自带的 QJsonDocument 也能输出 JSON，但它无法保证键(key)的顺序，
//       且对数组的换行/缩进格式不可定制。本文件手写序列化，做到两点：
//         1) 键顺序可控（按调用者给定的 keyOrder 输出）；
//         2) 针对不同数据形态用不同排版：
//            - 迷宫（二维字符串数组）：每行单独占一行，便于阅读；
//            - 玩家技能 PlayerSkills（二维整数对数组）：紧凑排在一行；
//            - 普通一维整数数组（如 B:[hp1,hp2,...]）：也排在一行。
//       所有函数都用 inline 修饰：允许该头文件被多个 .cpp 包含而不产生“重复定义”链接错误。
// ============================================================================
#ifndef JSON_WRITER_H
#define JSON_WRITER_H

#include <QJsonArray>    // QJsonArray：JSON 数组
#include <QJsonObject>   // QJsonObject：JSON 对象（键值对集合）
#include <QJsonValue>    // QJsonValue：可以是对象/数组/字符串/数字等任意 JSON 值
#include <QTextStream>   // QTextStream：文本输出流，序列化结果往它里面写

// 写入 indent 个空格，用于产生缩进。
inline void writeIndent(QTextStream &ts, int indent) {
    for (int i = 0; i < indent; ++i) ts << ' ';  // 循环输出单个空格字符 indent 次
}

// 前向声明：writeJsonValue 里会调用 writeJsonArray，而 writeJsonArray 又在其后才定义，
// 所以这里先“预告”一下它的存在，让编译器知道有这么个函数。
inline void writeJsonArray(QTextStream &ts, const QJsonArray &arr, int indent);

// 写出任意一个 JSON 值。根据实际类型分派到不同的输出方式（递归处理嵌套结构）。
inline void writeJsonValue(QTextStream &ts, const QJsonValue &v, int indent) {
    if (v.isObject()) {                    // 情况1：值是一个对象 { ... }
        QJsonObject obj = v.toObject();
        ts << "{\n";                        // 先输出左花括号并换行
        QStringList keys = obj.keys();      // 取出对象的所有键（QJsonObject 默认按键名字典序）
        for (int i = 0; i < keys.size(); ++i) {
            writeIndent(ts, indent + 2);    // 子项相对父级多缩进 2 个空格
            ts << '"' << keys[i] << "\": "; // 输出 "键名": （注意冒号后有个空格）
            writeJsonValue(ts, obj[keys[i]], indent + 2);  // 递归输出该键对应的值
            if (i < keys.size() - 1) ts << ',';  // 不是最后一项就补逗号
            ts << '\n';                      // 每个键值对后换行
        }
        writeIndent(ts, indent);            // 右花括号与父级对齐
        ts << '}';
    } else if (v.isArray()) {               // 情况2：值是数组 → 交给专门的数组函数处理
        writeJsonArray(ts, v.toArray(), indent);
    } else if (v.isString()) {              // 情况3：值是字符串 → 用双引号包起来
        ts << '"' << v.toString() << '"';
    } else {                                // 情况4：其余（数字/布尔）→ 这里统一按整数输出
        ts << v.toInt();
    }
}

// 写出一个 JSON 数组。这是本文件的核心：它先“嗅探”数组的形态，再选择排版方式。
inline void writeJsonArray(QTextStream &ts, const QJsonArray &arr, int indent) {
    // Distinguish maze (nested strings) from PlayerSkills (nested ints)
    // isNestedArr：数组非空，且第 0 个元素本身也是数组 → 说明这是“二维数组”。
    bool isNestedArr = !arr.isEmpty() && arr[0].isArray();
    // isMaze：在“二维数组”前提下，进一步看内层数组的第 0 个元素是不是字符串。
    //         是字符串 → 判定为迷宫（迷宫每格用字符串表示）；是数字则不是迷宫。
    bool isMaze = isNestedArr && !arr[0].toArray().isEmpty()
                  && arr[0].toArray()[0].isString();

    ts << '[';                              // 无论哪种情况，先输出左方括号
    if (isMaze) {                           // —— 形态A：迷宫（二维字符串数组），每行独立成行输出 ——
        ts << '\n';
        for (int i = 0; i < arr.size(); ++i) {   // 遍历每一行
            writeIndent(ts, indent + 4);          // 行首缩进（比外层多 4 空格）
            QJsonArray row = arr[i].toArray();    // 取出这一行（内层数组）
            ts << '[';
            for (int j = 0; j < row.size(); ++j) {// 遍历行内每个元素
                ts << '"' << row[j].toString() << '"';  // 元素按字符串加引号输出
                if (j < row.size() - 1) ts << ',';       // 行内元素之间加逗号
            }
            ts << ']';
            if (i < arr.size() - 1) ts << ',';    // 行与行之间加逗号
            ts << '\n';                            // 每行结束换行
        }
        writeIndent(ts, indent + 2);              // 收尾的右方括号缩进
    } else if (isNestedArr) {                     // —— 形态B：玩家技能 [[dmg,cd],...]（二维整数对），紧凑排一行 ——
        // PlayerSkills: [[dmg,cd], ...] — numbers, no quotes
        for (int i = 0; i < arr.size(); ++i) {
            QJsonArray pair = arr[i].toArray();   // 取出一对 [伤害, 冷却]
            ts << '[';
            for (int j = 0; j < pair.size(); ++j) {
                ts << QString::number(pair[j].toInt());  // 数字直接输出，不加引号
                if (j < pair.size() - 1) ts << ',';
            }
            ts << ']';
            if (i < arr.size() - 1) ts << ',';    // 各对之间加逗号（注意此分支全程不换行）
        }
    } else {                                      // —— 形态C：普通一维整数数组，紧凑排一行 ——
        // Simple array like B: [hp1,hp2,...]
        for (int i = 0; i < arr.size(); ++i) {
            ts << QString::number(arr[i].toInt());   // 逐个输出整数
            if (i < arr.size() - 1) ts << ',';
        }
    }
    ts << ']';                                     // 输出右方括号，数组结束
}

// Write a QJsonObject to stream with 2-space indent and guaranteed key order
// 顶层入口：把一个 JSON 对象按“调用者指定的键顺序 keyOrder”写出，缩进 2 空格。
// 这正是本文件相较 Qt 默认序列化的最大价值——键顺序完全可控、稳定可预期。
inline void writeOrderedJson(QTextStream &ts, const QJsonObject &root,
                              const QStringList &keyOrder) {
    ts << "{\n";                                // 顶层左花括号并换行
    for (int i = 0; i < keyOrder.size(); ++i) { // 严格按给定顺序逐个键输出
        ts << "  \"" << keyOrder[i] << "\": ";  // 顶层缩进固定 2 空格，输出 "键名":
        writeJsonValue(ts, root[keyOrder[i]], 2);  // 递归输出该键的值（当前缩进层级为 2）
        if (i < keyOrder.size() - 1) ts << ',';  // 非最后一个键补逗号
        ts << '\n';                              // 换行
    }
    ts << '}';                                   // 顶层右花括号收尾
}

#endif // JSON_WRITER_H
