#include "rdpch.h"

#include "Rod/Core/Profiler.h"
#include "Rod/Utils/Process.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h> // IWYU pragma: keep
#include <future>
#include <spawn.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

namespace Rod {

	namespace {
		auto BuildArguments(const std::vector<std::string>& arguments) -> std::vector<char*>
		{
			static constexpr auto profileLocation = ::Rod::Profiling::Location();
			[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

			std::vector<char*> argv;
			argv.reserve(arguments.size() + 1);
			for (const auto& argument : arguments)
			{
				// POSIX borrows strings without modifying them
				// NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast)
				argv.push_back(const_cast<char*>(argument.c_str()));
			}
			argv.push_back(nullptr);
			return argv;
		}
	}

	auto Process::Start(const std::vector<std::string>& arguments) -> ProcessResult
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (arguments.empty())
			return {.ExitCode = -1, .Output = "No executable specified."};

		auto argv = BuildArguments(arguments);
		std::promise<pid_t> child;
		std::thread([process = child.get_future()] mutable {
			const auto pid = process.get();
			if (pid > 0)
			{
				while (waitpid(pid, nullptr, 0) == -1 && errno == EINTR)
				{}
			}
		}).detach();
		pid_t process = 0;
		const int error = posix_spawnp(&process, argv.front(), nullptr, nullptr, argv.data(), environ);
		child.set_value(error == 0 ? process : 0);
		if (error != 0)
			return {.ExitCode = -1, .Output = std::strerror(error)};
		return {.ExitCode = 0, .Output = {}};
	}

	auto Process::Run(const std::vector<std::string>& arguments, bool captureErrors) -> ProcessResult
	{
		static constexpr auto profileLocation = ::Rod::Profiling::Location();
		[[maybe_unused]] const ::Rod::Profiling::CpuZone<profileLocation> profileZone;

		if (arguments.empty())
			return {.ExitCode = -1, .Output = "No executable specified."};

		auto argv = BuildArguments(arguments);

		constexpr size_t pipeEndCount = 2;
		std::array<int, pipeEndCount> output{};
		if (pipe2(output.data(), O_CLOEXEC) != 0)
			return {.ExitCode = -1, .Output = std::strerror(errno)};

		const auto [readEnd, writeEnd] = output;
		posix_spawn_file_actions_t actions;
		int error = posix_spawn_file_actions_init(&actions);
		if (error != 0)
		{
			close(readEnd);
			close(writeEnd);
			return {.ExitCode = -1, .Output = std::strerror(error)};
		}

		error = posix_spawn_file_actions_adddup2(&actions, writeEnd, STDOUT_FILENO);
		if (error == 0)
		{
			error = captureErrors ? posix_spawn_file_actions_adddup2(&actions, writeEnd, STDERR_FILENO)
			                      : posix_spawn_file_actions_addopen(&actions, STDERR_FILENO, "/dev/null", O_WRONLY, 0);
		}

		pid_t process = 0;
		if (error == 0)
			error = posix_spawnp(&process, argv.front(), &actions, nullptr, argv.data(), environ);
		posix_spawn_file_actions_destroy(&actions);
		close(writeEnd);

		ProcessResult result;
		if (error != 0)
		{
			close(readEnd);
			result.Output = std::strerror(error);
			return result;
		}

		constexpr size_t outputBufferSize = 4096;
		std::array<char, outputBufferSize> buffer{};
		ssize_t count{};
		while ((count = read(readEnd, buffer.data(), buffer.size())) != 0)
		{
			if (count > 0)
			{
				result.Output.append(buffer.data(), static_cast<size_t>(count));
			}
			else if (errno != EINTR)
			{
				break;
			}
		}
		close(readEnd);

		int status = 0;
		pid_t waited{};
		do
		{
			waited = waitpid(process, &status, 0);
		} while (waited == -1 && errno == EINTR);

		if (waited != -1 && WIFEXITED(status))
			result.ExitCode = WEXITSTATUS(status);
		return result;
	}

}
