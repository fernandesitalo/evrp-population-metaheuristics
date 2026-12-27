import glob
import sys

instances_paths = glob.glob("original/*")
for path in instances_paths:
    instance_name = path.split('\\')[1]
    f = open('adapted/{}'.format(instance_name), 'w')
    sys.stdout = f
    with open(path) as f:
        f.readline()
        f.readline()
        f.readline()

        optimal_value = float(f.readline().split(':')[1])
        fleet = float(f.readline().split(':')[1])
        clients = int(f.readline().split(':')[1])
        cs = float(f.readline().split(':')[1])
        load_capacity = float(f.readline().split(':')[1])
        energy_capacity = float(f.readline().split(':')[1])
        consumption_rate = float(f.readline().split(':')[1])
        dist_type = f.readline().split(':')[1]
        max_time = 99999999999999

        f.readline()

        coords = []
        while True:
            line = f.readline()
            if 'DEMAND_SECTION' in line:
                break
            _, x, y = line.split()
            coords.append((x, y))

        demands = []
        while True:
            line = f.readline()
            if 'STATIONS_COORD_SECTION' in line:
                break
            _, demand = line.split()
            demands.append(demand)

        cs_ids = []
        while True:
            line = f.readline()
            if 'DEPOT_SECTION' in line:
                break
            cs_ids.append(int(line) -1)

        print("StringID\tType\tx\ty\tdemand\tReadyTime\tDueDate\tServiceTime")

        print("D0\td\t{}\t{}\t{}\t{}\t{}\t{}".format(coords[0][0], coords[0][1], 0, 0, max_time, 0))

        for cs_id in cs_ids:
            print("S{}\tf\t{}\t{}\t{}\t{}\t{}\t{}".format(cs_id, coords[cs_id][0], coords[cs_id][1], 0, 0, max_time, 0))

        for client_id in range(1, clients):
            print("C{}\tc\t{}\t{}\t{}\t{}\t{}\t{}".format(client_id, coords[client_id][0], coords[client_id][1], demands[client_id], 0, max_time, 0))

        print()
        print("Q Vehicle fuel tank capacity /{}/".format(energy_capacity))
        print("C Vehicle load capacity /{}/".format(load_capacity))
        print("r fuel consumption rate /{}/".format(consumption_rate))
        print("g inverse refueling rate /{}/".format(1))
        print("v average Velocity /1.0/".format())
        print("VEHICLES: {}".format(int(fleet)))