#pragma once

#include "core/tool_interface.hpp"

namespace toolchains {

class ReadImageTool : public ITool {
public:
    std::string name() const override;
    std::string description() const override;
    std::string category() const override;
    ToolSchema schema() const override;
    ToolResult execute(const json& params) override;

private:
    std::string get_mime_type(const std::string& format) const;
    std::string encode_base64(const std::vector<uint8_t>& data) const;
};

} // namespace toolchains
