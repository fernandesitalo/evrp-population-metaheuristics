import matplotlib.pyplot as plt
import numpy as np
import sys


def add_series(x, y, color, line_style='-'):
    plt.plot(x, y, color=color, linestyle=line_style)


def add_axis_legend(label_x, label_y):
    plt.xlabel(label_x)
    plt.ylabel(label_y)


def plot_convergence(csv, path='plots/fullConvergence', start_index=0):
    it = csv['it'][start_index:]
    cost = csv['curCost'][start_index:]
    best_cost = csv['bestCost'][start_index:]

    add_series(it, cost, 'red', line_style='--')
    add_series(it, best_cost, 'blue', line_style=':')
    add_axis_legend('Iteration', 'Best Solution Fitness')

    plt.savefig(path)
    plt.clf()


def plot_non_improve(csv):
    x = csv['it']
    y = csv['nonImprovBestIt']

    add_series(x, y, 'red', line_style='--')
    add_axis_legend('', 'Number of iterations without best sol improvement')
    plt.savefig('plots/No improve')
    plt.clf()


def plot_non_change(csv):
    x = csv['it']
    y = csv['nonChangeCurIt']

    add_series(x, y, 'red', line_style='--')
    add_axis_legend('', 'Number of iterations without sol change')
    plt.savefig('plots/No Change')
    plt.clf()


def plot_search_space(csv):
    x = csv['it']
    y = csv['violations']

    add_series(x, y, 'red', line_style='--')
    add_axis_legend('Iteration', 'Allow Violations')
    plt.savefig('plots/Search Space')
    plt.clf()


def plot_time(csv):
    x = csv['it']
    y = csv['itTime']

    add_series(x, y, 'red', line_style='--')
    add_axis_legend('Iteration', 'Time ms')
    plt.savefig('plots/Iteration Time')
    plt.clf()


def find_first_valid_solution_iteration(results):
    start_index = 0
    violations = results['violations']
    for i in range(len(violations)):
        if violations[i] == 0:
            start_index = i
            break

    return start_index


archive_name = sys.argv[1]
# archive_name 'out/exec_c101C5.txt__BRKGA'
print(archive_name)

results = np.genfromtxt(archive_name, delimiter=',', names=True)


plot_convergence(results)
plot_non_improve(results)
plot_non_change(results)
plot_search_space(results)
plot_time(results)

start_index = find_first_valid_solution_iteration(results)

plot_convergence(results, start_index=start_index, path='plots/validConvergence')