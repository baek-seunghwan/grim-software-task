#include "BmpParser.h"
#include "CommandLineParser.h"
#include "Exceptions.h"
#include "FilterFactory.h"

#include <iostream>
#include <memory>
#include <vector>

int main(int argc, char* argv[]) {
    const char* exeName = argc > 0 ? argv[0] : "ImageProcessor";
    try {
        const ip::ProgramOptions options = ip::CommandLineParser::parse(argc, argv);
        if (options.showHelp) {
            ip::CommandLineParser::printUsage(exeName);
            return 0;
        }

        std::vector<std::unique_ptr<ip::FilterBase>> filters;
        filters.reserve(options.filterSpecs.size());
        for (const auto& spec : options.filterSpecs) {
            filters.push_back(ip::createFilter(spec, std::cout));
        }

        ip::ImageBuffer image = ip::BmpParser::loadFromFile(options.inputPath);
        std::cout << "Loaded: " << image.width() << " x " << image.height() << "\n";

        for (const auto& filter : filters) {
            filter->apply(image);
        }

        ip::BmpParser::saveToFile(options.outputPath, image);
        std::cout << "Saved:  " << options.outputPath << "\n";
        return 0;
    }
    catch (const ip::ArgumentError& e) {
        std::cerr << e.what() << "\n\n";
        ip::CommandLineParser::printUsage(exeName);
        return 4;
    }
    catch (const ip::BmpParseError& e) {
        std::cerr << e.what() << std::endl;
        return 2;
    }
    catch (const ip::FilterError& e) {
        std::cerr << e.what() << std::endl;
        return 3;
    }
    catch (const std::exception& e) {
        std::cerr << "Unexpected error: " << e.what() << std::endl;
        return 1;
    }
}
