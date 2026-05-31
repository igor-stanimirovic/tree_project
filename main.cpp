/*
TODO:
* test more and implement fixes
* add color
* add for ignore and hiden files
* implement help
*/



#include <iostream>
#include <optional>
#include <filesystem>
#include <span>
#include <variant>
#include <vector>
#include <Windows.h>


namespace fs = std::filesystem;

//Optional arguments
struct PrintOptions
{
	std::optional<size_t> max_depth{};
	fs::path dir_to_print{fs::current_path()};
};

constexpr std::string_view PATH_ARGUMENT_BEGIN{"--path="};

//Argument handler
PrintOptions create_print_options(std::span<char*> arguments)
{
	PrintOptions print_options{};

	size_t i{ 1 };
	while (i < arguments.size())
	{
		std::string argument{ arguments[i] };
		i++;

		if (argument == "-L")
		{
			if (arguments.size() == i)
			{
				std::cerr << "Wrong usecase of -L, needs to be followed by [number] ie the level.\n";
				continue;
			}

			std::string number_argument{ arguments[i] };
			i++;

			try
			{
				print_options.max_depth = std::stoul(number_argument);
			}
			catch (...)
			{
				std::cerr << "Wrong usecase of -L, needs to be followed by [integer] value.\n";
				continue;
			}

		}else if (argument.starts_with(PATH_ARGUMENT_BEGIN))
		{
			fs::path path{ argument.substr(PATH_ARGUMENT_BEGIN.size()) };
			//checks if path exists
			if (!fs::exists(path))
			{
				std::cerr << "Wrong usecase of --path=. Needs to be a valid or existing path.\n";
				continue;
			}
			print_options.dir_to_print = path;

		}

	}

	return print_options;
}

struct File
{
	fs::path path;
};

struct Directory
{
	fs::path path;
};

struct Root
{
	fs::path path;
};


using PrintableFileObject = std::variant<File, Directory, Root>;


class FileObjectPrinter
{
public:
	FileObjectPrinter(const PrintOptions& print_options)
		: m_options{print_options}
	{}
	void print()
	{
		std::visit(FileObjectPrinter{m_options }, PrintableFileObject{ Root{m_options.dir_to_print} });
	}
	// Overloading the function call operator
	void operator()(const File& file)
	{
		if (exceeds_depth())
			return;
		std::cout << file.path.filename() << '\n';
	}
	void operator()(const Directory& directory)
	{ 
		if (exceeds_depth())
			return;
		std::cout << directory.path.filename() << '\n';
		print_children(directory.path);
	}
	void operator()(const Root& root)
	{ 
		std::cout << ".\n";
		print_children(root.path);
	}
private:
	// For reference:
	// │
	//
	// └
	//
	// ─
	//
	// ├
	void print_prefix(bool is_last)
	{
		if (exceeds_depth())
			return;
		for (bool has_more_siblings : m_stack)
		{
			if (has_more_siblings)
				std::cout << "│   ";
			else
				std::cout << "    ";
		}

		std::cout << (is_last ? "└── " : "├── ");

	}

	void print_children(const fs::path& path)
	{
		if (m_options.max_depth.has_value() && m_stack.size() >= *m_options.max_depth)
			return;

		std::vector<fs::path> children{};
		for (const auto& child : fs::directory_iterator(path))
		{
			children.push_back(child);
		}
		
		for (size_t i{}; i < children.size(); i++)
		{
			bool is_last{i + 1 == children.size()};
			print_prefix(is_last);

			m_stack.push_back(!is_last);
			std::visit(*this, crete_printable(children[i]));
			m_stack.pop_back();
		}
	}

	bool exceeds_depth()
	{
		return m_options.max_depth.has_value() && m_stack.size() > *m_options.max_depth;
	}

	PrintableFileObject crete_printable(const fs::path& path)
	{
		if (fs::is_directory(path))
			return Directory{ path };
		return File{ path };
	}
private:
	std::vector<bool> m_stack{};
	PrintOptions m_options{};
};


int main(int argc, char* argv[])
{
	//Fot WINDOWNS console character output
	SetConsoleOutputCP(CP_UTF8);

	auto print_options{ create_print_options({argv, static_cast<size_t>(argc)}) };

	std::cout << "---OPTIONS---\n";
	std::cout << "dir to print " << print_options.dir_to_print.filename() << '\n';
	std::cout << "max depth " << (print_options.max_depth.has_value() ? std::to_string(*print_options.max_depth) : "Infinite") << '\n';

	FileObjectPrinter printer(print_options);
	printer.print();

	return 0;
}