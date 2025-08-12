#include <iostream>
#include <string>
#include <format>
#include <stdexcept>
#include <vector>
#include <set>
#include <utility>
#include <limits>
#include <random>
#include <chrono>
#include <mutex>
#include <thread>
#include <stop_token>
#include <cstddef>

int main()
{
	try
	{
		int weightCapacity;
		std::vector<std::pair<int, int>> valuesAndWeights;

		std::cout << "Knapsack weight capacity> ";
		std::cin >> weightCapacity;
		std::cout << '\n';

		if (weightCapacity <= 0)
			throw std::runtime_error{ "Knapsack must be able to contain > 0 units" };

		while (true)
		{
			int value, weight;

			std::cout << std::format("Item {}:\n", valuesAndWeights.size() + 1);
			std::cout << "Value> ";
			std::cin >> value;
			std::cout << "Weight> ";
			std::cin >> weight;
			std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

			valuesAndWeights.emplace_back(value, weight);

			std::string temp;
			std::cout << "Hit enter to continue> ";
			std::getline(std::cin, temp);
			std::cout << '\n';

			if (!temp.empty())
				break;
		}
		std::cout << std::string(50, '-') << '\n';
		
		std::mutex mtx;
		std::vector<std::pair<int, int>> knapsackItems;

		auto sum_weights = [](const std::vector<std::pair<int, int>>& items) {
			int output = 0;
			
			for (const auto [_, weight] : items)
				output += weight;

			return output;
		};

		auto sum_values = [](const std::vector<std::pair<int, int>>& items) {
			int output = 0;

			for (const auto [value, _] : items)
				output += value;

			return output;
		};

		auto func = [&](std::stop_token st) {
			std::vector<std::pair<int, int>> bestCombination;

			while (!st.stop_requested())
			{
				std::vector<std::pair<int, int>> items{ valuesAndWeights };
				std::random_device rd;

				while (sum_weights(items) > weightCapacity)
				{
					std::uniform_int_distribution<std::size_t> dist(0, items.size() - 1);
					items.erase(items.begin() + dist(rd));
				}

				if (sum_values(items) > sum_values(bestCombination))
					bestCombination = std::move(items);
			}

			std::unique_lock<std::mutex> lck{ mtx };

			if (sum_values(bestCombination) > sum_values(knapsackItems))
				knapsackItems = std::move(bestCombination);
		};

		{
			std::stop_source src;
			std::vector<std::jthread> threads(std::thread::hardware_concurrency() - 1);

			for (auto& thr : threads)
				thr = std::jthread{ func, src.get_token() };

			std::this_thread::sleep_for(std::chrono::seconds(1));
			src.request_stop();
		} // allow threads to be joined

		std::cout << "Best combination (values): ";
		for (const auto [value, _] : knapsackItems)
			std::cout << value << ' ';
		std::cout << '\n';
		std::cin.get();
	}
	catch (const std::exception& e)
	{
		std::cout << "Error> " << e.what() << '\n';
		return 1;
	}

	return 0;
}