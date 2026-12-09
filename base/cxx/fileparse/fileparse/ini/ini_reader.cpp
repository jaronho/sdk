#include "ini_reader.h"

#include <algorithm>
#include <map>
#include <sstream>

namespace ini
{
template<typename in_value, typename out_type>
out_type convert(const in_value& t)
{
    std::stringstream ss;
    ss << t;
    out_type result;
    ss >> result;
    return result;
}

namespace
{
/**
 * @brief 构建节映射
 * @param sections 节列表
 * @return 节名称到节的映射
 */
std::map<std::string, const IniSection*> buildSectionMap(const std::vector<IniSection>& sections)
{
    std::map<std::string, const IniSection*> sectionMap;
    for (const auto& section : sections)
    {
        sectionMap.emplace(section.name, &section);
    }
    return sectionMap;
}

/**
 * @brief 构建项映射
 * @param section 节
 * @return 键到项的映射
 */
std::map<std::string, const IniItem*> buildItemMap(const IniSection& section)
{
    std::map<std::string, const IniItem*> itemMap;
    for (const auto& item : section.items)
    {
        itemMap.emplace(item.key, &item);
    }
    return itemMap;
}

/**
 * @brief 添加项变更
 * @param section 节名称
 * @param key 键
 * @param type 变更类型
 * @param oldValue 重载前值
 * @param newValue 重载后值
 * @param oldComment 重载前项注释
 * @param newComment 重载后项注释
 * @param itemChanges [输出]项变更列表
 */
void appendItemChange(const std::string& section, const std::string& key, IniChangeType type, const std::string& oldValue,
                      const std::string& newValue, const std::string& oldComment, const std::string& newComment,
                      std::vector<IniItemChange>* itemChanges)
{
    if (itemChanges)
    {
        IniItemChange change;
        change.section = section;
        change.key = key;
        change.type = type;
        change.oldValue = oldValue;
        change.newValue = newValue;
        change.oldComment = oldComment;
        change.newComment = newComment;
        itemChanges->emplace_back(change);
    }
}

/**
 * @brief 比较两个节的项差异
 * @param oldSection 重载前的节
 * @param newSection 重载后的节
 * @param itemChanges [输出]项变更列表
 */
void diffItems(const IniSection& oldSection, const IniSection& newSection, std::vector<IniItemChange>* itemChanges)
{
    auto oldItemMap = buildItemMap(oldSection);
    auto newItemMap = buildItemMap(newSection);
    for (const auto& oldItem : oldSection.items)
    {
        auto iter = newItemMap.find(oldItem.key);
        if (newItemMap.end() == iter)
        {
            appendItemChange(oldSection.name, oldItem.key, IniChangeType::removed, oldItem.value, "", oldItem.comment, "", itemChanges);
            continue;
        }
        const auto& newItem = *iter->second;
        if (oldItem.value != newItem.value || oldItem.comment != newItem.comment)
        {
            appendItemChange(oldSection.name, oldItem.key, IniChangeType::modified, oldItem.value, newItem.value, oldItem.comment,
                             newItem.comment, itemChanges);
        }
    }
    for (const auto& newItem : newSection.items)
    {
        if (oldItemMap.end() != oldItemMap.find(newItem.key))
        {
            continue;
        }
        appendItemChange(newSection.name, newItem.key, IniChangeType::added, "", newItem.value, "", newItem.comment, itemChanges);
    }
}

/**
 * @brief 比较重载前后的节差异
 * @param oldSections 重载前的节列表
 * @param newSections 重载后的节列表
 * @param sectionChanges [输出]节变更列表
 * @param itemChanges [输出]项变更列表
 */
void diffSections(const std::vector<IniSection>& oldSections, const std::vector<IniSection>& newSections,
                  std::vector<IniSectionChange>* sectionChanges, std::vector<IniItemChange>* itemChanges)
{
    auto oldSectionMap = buildSectionMap(oldSections);
    auto newSectionMap = buildSectionMap(newSections);
    for (const auto& oldSection : oldSections)
    {
        auto iter = newSectionMap.find(oldSection.name);
        if (newSectionMap.end() == iter)
        {
            if (sectionChanges)
            {
                IniSectionChange sectionChange;
                sectionChange.name = oldSection.name;
                sectionChange.type = IniChangeType::removed;
                sectionChange.oldComment = oldSection.comment;
                sectionChanges->emplace_back(sectionChange);
            }
            for (const auto& item : oldSection.items)
            {
                appendItemChange(oldSection.name, item.key, IniChangeType::removed, item.value, "", item.comment, "", itemChanges);
            }
            continue;
        }
        const auto& newSection = *iter->second;
        if (sectionChanges && oldSection.comment != newSection.comment)
        {
            IniSectionChange sectionChange;
            sectionChange.name = oldSection.name;
            sectionChange.type = IniChangeType::modified;
            sectionChange.oldComment = oldSection.comment;
            sectionChange.newComment = newSection.comment;
            sectionChanges->emplace_back(sectionChange);
        }
        diffItems(oldSection, newSection, itemChanges);
    }
    for (const auto& newSection : newSections)
    {
        if (oldSectionMap.end() != oldSectionMap.find(newSection.name))
        {
            continue;
        }
        if (sectionChanges)
        {
            IniSectionChange sectionChange;
            sectionChange.name = newSection.name;
            sectionChange.type = IniChangeType::added;
            sectionChange.newComment = newSection.comment;
            sectionChanges->emplace_back(sectionChange);
        }
        for (const auto& item : newSection.items)
        {
            appendItemChange(newSection.name, item.key, IniChangeType::added, "", item.value, "", item.comment, itemChanges);
        }
    }
}
} // namespace

int IniReader::open(const std::string& filename, std::string& errorDesc)
{
    m_filename = filename;
    return IniFile::open(filename, false, errorDesc);
}

int IniReader::reload(std::string& errorDesc, std::vector<IniSectionChange>* sectionChanges, std::vector<IniItemChange>* itemChanges)
{
    if (sectionChanges)
    {
        sectionChanges->clear();
    }
    if (itemChanges)
    {
        itemChanges->clear();
    }
    auto oldSections = getSections();
    auto ret = IniFile::open(m_filename, false, errorDesc);
    if (0 != ret)
    {
        return ret;
    }
    if (sectionChanges || itemChanges)
    {
        diffSections(oldSections, getSections(), sectionChanges, itemChanges);
    }
    return 0;
}

std::vector<IniSection> IniReader::getSections() const
{
    return IniFile::getSections();
}

std::vector<std::string> IniReader::getCommentFlags() const
{
    return IniFile::getCommentFlags();
}

bool IniReader::hasSection(const std::string& name) const
{
    return IniFile::hasSection(name);
}

bool IniReader::getSectionComment(const std::string& name, std::string& comment) const
{
    return IniFile::getSectionComment(name, comment);
}

bool IniReader::hasItem(const std::string& name, const std::string& key) const
{
    return IniFile::hasItem(name, key);
}

bool IniReader::getComment(const std::string& name, const std::string& key, std::string& comment) const
{
    return IniFile::getComment(name, key, comment);
}

bool IniReader::getBool(const std::string& name, const std::string& key, bool defaultValue) const
{
    std::string value;
    if (getValue(name, key, value))
    {
        std::transform(value.begin(), value.end(), value.begin(), tolower);
        return 0 == value.compare("true");
    }
    return defaultValue;
}

int IniReader::getInt(const std::string& name, const std::string& key, int defaultValue) const
{
    std::string value;
    if (getValue(name, key, value))
    {
        return convert<std::string, int>(value);
    }
    return defaultValue;
}

unsigned int IniReader::getUInt(const std::string& name, const std::string& key, unsigned int defaultValue) const
{
    std::string value;
    if (getValue(name, key, value))
    {
        return convert<std::string, unsigned int>(value);
    }
    return defaultValue;
}

long IniReader::getLong(const std::string& name, const std::string& key, long defaultValue) const
{
    std::string value;
    if (getValue(name, key, value))
    {
        return convert<std::string, long>(value);
    }
    return defaultValue;
}

unsigned long IniReader::getULong(const std::string& name, const std::string& key, unsigned long defaultValue) const
{
    std::string value;
    if (getValue(name, key, value))
    {
        return convert<std::string, unsigned long>(value);
    }
    return defaultValue;
}

long long IniReader::getLongLong(const std::string& name, const std::string& key, long long defaultValue) const
{
    std::string value;
    if (getValue(name, key, value))
    {
        return convert<std::string, long long>(value);
    }
    return defaultValue;
}

unsigned long long IniReader::getULongLong(const std::string& name, const std::string& key, unsigned long long defaultValue) const
{
    std::string value;
    if (getValue(name, key, value))
    {
        return convert<std::string, unsigned long long>(value);
    }
    return defaultValue;
}

float IniReader::getFloat(const std::string& name, const std::string& key, float defaultValue) const
{
    std::string value;
    if (getValue(name, key, value))
    {
        return convert<std::string, float>(value);
    }
    return defaultValue;
}

double IniReader::getDouble(const std::string& name, const std::string& key, double defaultValue) const
{
    std::string value;
    if (getValue(name, key, value))
    {
        return convert<std::string, double>(value);
    }
    return defaultValue;
}

std::string IniReader::getString(const std::string& name, const std::string& key, std::string defaultValue) const
{
    std::string value;
    if (IniFile::getValue(name, key, value))
    {
        return value;
    }
    return defaultValue;
}

bool IniReader::isAllowAutoCreate() const
{
    return false;
}
} // namespace ini
