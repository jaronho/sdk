#pragma once
#include "inifile.h"

namespace ini
{
/**
 * @brief 变更类型
 */
enum class IniChangeType
{
    added, /* 新增 */
    removed, /* 删除 */
    modified /* 修改 */
};

/**
 * @brief 节变更
 */
struct IniSectionChange
{
    std::string name; /* 节名称 */
    IniChangeType type = IniChangeType::modified; /* 变更类型 */
    std::string oldComment; /* 重载前节注释 */
    std::string newComment; /* 重载后节注释 */
};

/**
 * @brief 项变更
 */
struct IniItemChange
{
    std::string section; /* 节名称 */
    std::string key; /* 键 */
    IniChangeType type = IniChangeType::modified; /* 变更类型 */
    std::string oldValue; /* 重载前值 */
    std::string newValue; /* 重载后值 */
    std::string oldComment; /* 重载前项注释 */
    std::string newComment; /* 重载后项注释 */
};

/**
 * @brief INI文件查看器
 */
class IniReader : protected IniFile
{
public:
    virtual ~IniReader() = default;

    /**
     * @brief 打开文件
     * @param filename 文件名, 例如: "test.ini", "../test.ini", "temp\\test.ini"
     * @param errorDesc [输出]错误信息
     * @return 0-成功, 1-文件无法打开, 2-不匹配']', 3-节名称为空, 4-节名称重复, 5-项解析出错, 6-键名称重复
     */
    int open(const std::string& filename, std::string& errorDesc);

    /**
     * @brief 重载文件
     * @param errorDesc [输出]错误信息
     * @param sectionChanges [输出]重载前后变化的节注释列表(选填)
     * @param itemChanges [输出]重载前后变化的项目及项注释列表(选填)
     * @return 0-成功, 1-文件无法打开, 2-不匹配']', 3-节名称为空, 4-节名称重复, 5-项解析出错, 6-键名称重复
     */
    int reload(std::string& errorDesc, std::vector<IniSectionChange>* sectionChanges = nullptr,
               std::vector<IniItemChange>* itemChanges = nullptr);

    /**
     * @brief 获取节列表
     * @return 节列表
     */
    std::vector<IniSection> getSections() const;

    /**
     * @brief 获取注释标识符列表
     * @return 标识符列表
     */
    std::vector<std::string> getCommentFlags() const;

    /**
     * @brief 是否存在节
     * @param name 节名称
     * @return true-存在, false-不存在
     */
    bool hasSection(const std::string& name) const;

    /**
     * @brief 获取节注释
     * @param name 节名称
     * @param comment [输出]注释
     * @return true-成功, false-失败(不存在)
     */
    bool getSectionComment(const std::string& name, std::string& comment) const;

    /**
     * @brief 是否存在项
     * @param name 节名称
     * @param key 键
     * @return true-存在, false-不存在
     */
    bool hasItem(const std::string& name, const std::string& key) const;

    /**
     * @brief 获取项注释
     * @param name 节名称
     * @param key 键
     * @param comment [输出]注释
     * @return true-成功, false-失败(不存在)
     */
    bool getComment(const std::string& name, const std::string& key, std::string& comment) const;

    /**
     * @brief 获取布尔型
     * @param name 节名称
     * @param key 键
     * @param defaultValue 默认值
     * @return 值
     */
    bool getBool(const std::string& name, const std::string& key, bool defaultValue = false) const;

    /**
     * @brief 获取整型
     * @param name 节名称
     * @param key 键
     * @param defaultValue 默认值
     * @return 值
     */
    int getInt(const std::string& name, const std::string& key, int defaultValue = 0) const;

    /**
     * @brief 获取无符号整型
     * @param name 节名称
     * @param key 键
     * @param defaultValue 默认值
     * @return 值
     */
    unsigned int getUInt(const std::string& name, const std::string& key, unsigned int defaultValue = 0) const;

    /**
     * @brief 获取长整型
     * @param name 节名称
     * @param key 键
     * @param defaultValue 默认值
     * @return 值
     */
    long getLong(const std::string& name, const std::string& key, long defaultValue = 0) const;

    /**
     * @brief 获取无符号长整型
     * @param name 节名称
     * @param key 键
     * @param defaultValue 默认值
     * @return 值
     */
    unsigned long getULong(const std::string& name, const std::string& key, unsigned long defaultValue = 0) const;

    /**
     * @brief 获取64位长整型
     * @param name 节名称
     * @param key 键
     * @param defaultValue 默认值
     * @return 值
     */
    long long getLongLong(const std::string& name, const std::string& key, long long defaultValue = 0) const;

    /**
     * @brief 获取无符号64位长整型
     * @param name 节名称
     * @param key 键
     * @param defaultValue 默认值
     * @return 值
     */
    unsigned long long getULongLong(const std::string& name, const std::string& key, unsigned long long defaultValue = 0) const;

    /**
     * @brief 获取单精度浮点型
     * @param name 节名称
     * @param key 键
     * @param defaultValue 默认值
     * @return 值
     */
    float getFloat(const std::string& name, const std::string& key, float defaultValue = 0.0f) const;

    /**
     * @brief 获取双精度浮点型
     * @param name 节名称
     * @param key 键
     * @param defaultValue 默认值
     * @return 值
     */
    double getDouble(const std::string& name, const std::string& key, double defaultValue = 0.0) const;

    /**
     * @brief 获取字符串
     * @param name 节名称
     * @param key 键
     * @param defaultValue 默认值
     * @return 值
     */
    std::string getString(const std::string& name, const std::string& key, std::string defaultValue = std::string()) const;

    /**
     * @brief 是否允许创建节/项
     * @return false-不允许
     */
    bool isAllowAutoCreate() const override;

private:
    std::string m_filename; /* 配置文件名 */
};
} // namespace ini
