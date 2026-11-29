/**
 * @file CommandLineParser.cpp
 */

#include "CommandLineParser.h"
#include "Exceptions.h"

#include <iostream>
#include <string_view>

namespace ip {

namespace {

std::string nextArg(int argc, char* argv[], int& i, const std::string& flag) {
    if (i + 1 >= argc || argv[i + 1][0] == '\0') {
        throw ArgumentError(flag + ": missing value");
    }
    return argv[++i];
}

std::string_view trim(std::string_view value) {
    constexpr std::string_view whitespace = " \t\r\n";
    const auto first = value.find_first_not_of(whitespace);
    if (first == std::string_view::npos) {
        return {};
    }
    return value.substr(first, value.find_last_not_of(whitespace) - first + 1);
}

std::vector<std::string> parsePipeline(std::string_view pipeline) {
    std::vector<std::string> specs;
    for (;;) {
        const auto comma = pipeline.find(',');
        const auto spec = trim(pipeline.substr(0, comma));
        if (spec.empty()) {
            throw ArgumentError("--pipeline contains an empty filter");
        }
        specs.emplace_back(spec);
        if (comma == std::string_view::npos) {
            return specs;
        }
        pipeline.remove_prefix(comma + 1);
    }
}

} // anonymous namespace

ProgramOptions CommandLineParser::parse(int argc, char* argv[]) {
    ProgramOptions options;
    std::string filter;
    std::string pipeline;
    std::string threshold;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "--input" || arg == "-i") {
            options.inputPath = nextArg(argc, argv, i, arg);
        }
        else if (arg == "--output" || arg == "-o") {
            options.outputPath = nextArg(argc, argv, i, arg);
        }
        else if (arg == "--filter" || arg == "-f") {
            filter = trim(nextArg(argc, argv, i, arg));
            if (filter.empty()) {
                throw ArgumentError(arg + ": missing filter name");
            }
        }
        else if (arg == "--pipeline") {
            pipeline = nextArg(argc, argv, i, arg);
        }
        else if (arg == "--threshold") {
            threshold = nextArg(argc, argv, i, arg);
        }
        else if (arg == "--help" || arg == "-h") {
            options.showHelp = true;
            return options;
        }
        else {
            throw ArgumentError("Unknown option: " + arg);
        }
    }

    if (options.inputPath.empty()) {
        throw ArgumentError("--input is required");
    }
    if (options.outputPath.empty()) {
        throw ArgumentError("--output is required");
    }
    if (filter.empty() == pipeline.empty()) {
        throw ArgumentError("Specify exactly one of --filter and --pipeline");
    }

    if (!pipeline.empty()) {
        if (!threshold.empty()) {
            throw ArgumentError("Specify threshold:<n> inside --pipeline");
        }
        options.filterSpecs = parsePipeline(pipeline);
        return options;
    }

    if (threshold.empty()) {
        options.filterSpecs.push_back(filter);
    }
    else {
        if (filter.rfind("threshold:", 0) == 0) {
            throw ArgumentError("Specify the threshold value only once");
        }
        if (filter != "threshold") {
            options.filterSpecs.push_back(filter);
        }
        options.filterSpecs.push_back("threshold:" + threshold);
    }

    return options;
}

void CommandLineParser::printUsage(const std::string& exeName) {
    std::cout
        << "Usage:\n"
        << "  " << exeName << " --input <path> --output <path> --filter <name>\n\n"
        << "  " << exeName << " --input <path> --output <path> --pipeline <filters>\n\n"
        << "Options:\n"
        << "  -i, --input   <path>   Input BMP file (24-bit, uncompressed)\n"
        << "  -o, --output  <path>   Output BMP file\n"
        << "  -f, --filter  <name>   Single filter with optional colon-separated parameters\n"
        << "      --pipeline <list> Comma-separated filters applied from left to right\n"
        << "      --threshold <n>   Apply threshold after --filter, or set it for -f threshold\n"
        << "  -h, --help            Show this message\n\n"
        << "Filters:\n"
        << "  grayscale, brightness:<offset>, contrast:<factor>, threshold[:<n>]\n"
        << "  blur, sharpen, histogram, crop:<x>:<y>:<width>:<height>\n"
        << "  resize:<width>:<height>, flip-horizontal, flip-vertical\n\n"
        << "Examples:\n"
        << "  " << exeName << " -i input.bmp -o result.bmp -f grayscale\n"
        << "  " << exeName << " -i input.bmp -o result.bmp -f blur --threshold 128\n"
        << "  " << exeName << " -i input.bmp -o result.bmp --pipeline \"grayscale,blur,threshold:128\"\n";
}

} // namespace ip
