//Changes must by copied to libplankton (https://github.com/stuarthayhurst/libplankton)

#include <iostream>
#include <mutex>
#include <string>
#include <sstream>

#include "logging.hpp"

/*
 - Implements a synchronised output stream
 - A lock is shared between the threads, and used when flushing the buffers
   - This means that multiple output helpers don't race
 - Output is buffered per-thread, per-helper
   - This means multiple writes to the same helper from different threads don't get mixed up
*/

namespace tangle {
  namespace utils {
    namespace {
      std::mutex outputLock;
    }

    OutputHelper::OutputHelper(std::ostream& output, const std::string& pre):
      outputStream(output), prefix(pre) {}

    OutputHelper::OutputHelper(std::ostream& output, const std::string& pre, const char* colour):
      outputStream(output), prefix(colour + pre + colour::reset) {}

    //Output the stored string
    OutputHelper& OutputHelper::operator << (std::ostream& (*newStream)(std::ostream&)) {
      //Safely output the prefix, buffered string and new line
      outputLock.lock();
      this->outputStream << this->prefix << this->storageStream.str() << newStream;
      outputLock.unlock();

      //Clear the storage
      this->storageStream.clear();
      this->storageStream.str(std::string());

      return *this;
    }

    /*
     - Immediately print an empty line, without modifying the synchronised buffer
     - Allows clearing the output stream's buffer, without clearing the synchronised buffer
    */
    void OutputHelper::printEmptyLine() {
      outputLock.lock();
      this->outputStream << std::endl;
      outputLock.unlock();
    }

    /*NOLINTBEGIN(cppcoreguidelines-avoid-non-const-global-variables,
                  cppcoreguidelines-interfaces-global-init)*/
    thread_local std::stringstream OutputHelper::storageStream = std::stringstream("");

    OutputHelper error(std::cerr, "ERROR: ", colour::red);
    OutputHelper warning(std::cerr, "WARNING: ", colour::yellow);
    OutputHelper status(std::cout, "STATUS: ", colour::green);
    OutputHelper normal(std::cout, "", colour::none);
    /*NOLINTEND(cppcoreguidelines-avoid-non-const-global-variables,
                cppcoreguidelines-interfaces-global-init)*/
  }
}
