#pragma once

#include <codecvt>
#include <locale>
#include <string>

// 包装 wstring/wbuffer_convert 所用的绑定本地环境平面的工具
template<class Facet>
struct deletable_facet : Facet
{
	template<class ...Args>
	explicit deletable_facet(Args&& ...args) : Facet(std::forward<Args>(args)...) {}
	~deletable_facet() override = default;
};

namespace coding {

#ifdef _WIN32
	//GBK locale name in windows
	constexpr const char* GBK_LOCALE_NAME = ".936";
#else
	constexpr const char* GBK_LOCALE_NAME = "zh_CN.GBK";
#endif

	inline bool IsGBK(const char* cpszData, int nStrLen) 
	{
		int i = 0;
		while (i < nStrLen) {
			if (cpszData[i] <= 0x7f) {
				//编码小于等于127,只有一个字节的编码，兼容ASCII
				i++;
				continue;
			}
			else {
				//大于127的使用双字节编码
				if (cpszData[i] >= 0x81 &&
					cpszData[i] <= 0xfe &&
					cpszData[i + 1] >= 0x40 &&
					cpszData[i + 1] <= 0xfe &&
					cpszData[i + 1] != 0xf7) {
					i += 2;
					continue;
				}
				else {
					return false;
				}
			}
		}
		return true;
	}

	inline int PreNUm(const char byte) 
	{
		unsigned char mask = 0x80;
		int num = 0;
		for (int i = 0; i < 8; i++) {
			if ((byte & mask) == mask) {
				mask = mask >> 1;
				num++;
			}
			else {
				break;
			}
		}
		return num;
	}

	inline bool IsUtf8(const char* cpszData, int nStrLen) 
	{
		int num = 0;
		int i = 0;
		while (i < nStrLen) {
			if ((cpszData[i] & 0x80) == 0x00) {
				// 0XXX_XXXX
				i++;
				continue;
			}
			else if ((num = PreNUm(cpszData[i])) > 2) {
				// 110X_XXXX 10XX_XXXX
				// 1110_XXXX 10XX_XXXX 10XX_XXXX
				// 1111_0XXX 10XX_XXXX 10XX_XXXX 10XX_XXXX
				// 1111_10XX 10XX_XXXX 10XX_XXXX 10XX_XXXX 10XX_XXXX
				// 1111_110X 10XX_XXXX 10XX_XXXX 10XX_XXXX 10XX_XXXX 10XX_XXXX
				// preNUm() 返回首个字节8个bits中首�?0bit前面1bit的个数，该数量也是该字符所使用的字节数        
				i++;
				for (int j = 0; j < num - 1; j++) {
					//判断后面num - 1 个字节是不是都是10开
					if ((cpszData[i] & 0xc0) != 0x80) {
						return false;
					}
					i++;
				}
			}
			else {
				//其他情况说明不是utf-8
				return false;
			}
		}
		return true;
	}

	inline std::wstring utf8_to_wstr(const std::string& strUTF8) {
		std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
		return converter.from_bytes(strUTF8);
	}

	inline std::string wstr_to_utf8(const std::wstring& wstr) {
		std::wstring_convert<std::codecvt_utf8<wchar_t>> convert;
		return convert.to_bytes(wstr);
	}

	inline std::wstring gbk_to_wstr(const std::string& strGBK) {
		using codecvt = deletable_facet<std::codecvt_byname<wchar_t, char, mbstate_t>>;
		std::wstring_convert<codecvt> convert(new codecvt(GBK_LOCALE_NAME));
		return convert.from_bytes(strGBK);
	}

	inline std::string wstr_to_gbk(const std::wstring& wstr) {
		using codecvt = deletable_facet<std::codecvt_byname<wchar_t, char, mbstate_t>>;
		std::wstring_convert<codecvt> convert(new codecvt(GBK_LOCALE_NAME));
		return convert.to_bytes(wstr);
	}

	inline std::string utf8_to_gbk(const std::string& strUTF8)
	{
		std::wstring tmp_wstr = utf8_to_wstr(strUTF8);
		return wstr_to_gbk(tmp_wstr);
	}

	inline std::string gbk_to_utf8(const std::string& strGBK)
	{
		std::wstring tmp_wstr = gbk_to_wstr(strGBK);
		return wstr_to_utf8(tmp_wstr);
	}

	inline std::string utf8_to_gbk_s(const std::string& strData)
	{
		if (IsUtf8(strData.c_str(), strData.size()))
		{
			std::wstring tmp_wstr = utf8_to_wstr(strData);
			return wstr_to_gbk(tmp_wstr);
		}
		if (IsGBK(strData.c_str(), strData.size()))
			return strData;
		return "wrong coding(utf8_to_gbk), not utf8 or gbk";
	}

	inline std::string gbk_to_utf8_s(const std::string& strData)
	{
		if (IsGBK(strData.c_str(), strData.size()))
		{
			std::wstring tmp_wstr = gbk_to_wstr(strData);
			return wstr_to_utf8(tmp_wstr);
		}
		if (IsUtf8(strData.c_str(), strData.size()))
			return strData;
		return "wrong coding(gbk_to_utf8), not utf8 or gbk";
	}
};
