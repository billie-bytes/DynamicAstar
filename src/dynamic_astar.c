#define ABS(x) ((x) < 0 ? -(x) : (x))

static unsigned int next_seed = 1;
void simple_srand(unsigned int seed) { next_seed = seed; }
int simple_rand(void) {
    next_seed = next_seed * 1103515245 + 12345;
    return (unsigned int)(next_seed / 65536) % 32768;
}

int memory_pool[200000];
int memory_index = 0;
int permanent_memory_index = 0;

void resetVolatileMemory() {
    memory_index = permanent_memory_index;
}

void* simple_malloc(unsigned int size) {
    unsigned int alloc_size = (size + 3) / 4;
    void* ptr = &memory_pool[memory_index];
    memory_index += alloc_size;
    return ptr;
}

int* obstacle_grid;
unsigned int grid_n, grid_m;

int get_heuristic(int x1, int y1, int x2, int y2) {
    // Using Manhattan to restrict to 4-way movement
    return ABS(x1 - x2) + ABS(y1 - y2);
}

int* initSimulation(unsigned int n, unsigned int m, unsigned int seed) {
    memory_index = 0;
    simple_srand(seed);
    grid_n = n; 
    grid_m = m;
    
    unsigned int totalSize = n * m;
    obstacle_grid = (int*)simple_malloc(totalSize * sizeof(int));
    
    for(unsigned int i = 0; i < totalSize; i++) {
        // 25% chance of an obstacle (-1)
        obstacle_grid[i] = (simple_rand() % 100 < 25) ? -1 : 1; 
    }
    obstacle_grid[0] = 1; // Just making sure spawn is always walkable
    
    permanent_memory_index = memory_index; // Lock grid layout in memory
    return obstacle_grid;
}

int* getPath(int startX, int startY, int targetX, int targetY) {
    int totalSize = grid_n * grid_m;
    int* g_cost = (int*)simple_malloc(totalSize * sizeof(int));
    int* parent = (int*)simple_malloc(totalSize * sizeof(int));
    int* open_list = (int*)simple_malloc(totalSize * sizeof(int));
    int* closed_list = (int*)simple_malloc(totalSize * sizeof(int));

    for (int i = 0; i < totalSize; i++) {
        g_cost[i] = 999999;
        parent[i] = -1;
        open_list[i] = 0;
        closed_list[i] = 0;
    }

    int startIdx = startY * grid_n + startX;
    g_cost[startIdx] = 0;
    open_list[startIdx] = 1;

    while (1) {
        int current = -1;
        int lowest_f = 999999;

        // The main crux of the algorithm f(n) = g(n) + h(n) is here
        for (int i = 0; i < totalSize; i++) {
            if (open_list[i]) {
                int h = get_heuristic(i % grid_n, i / grid_n, targetX, targetY);
                int f = g_cost[i] + h;
                if (f < lowest_f) {
                    lowest_f = f;
                    current = i;
                }
            }
        }

        if (current == -1 || current == (targetY * grid_n + targetX)) {
            break; 
        }

        open_list[current] = 0;
        closed_list[current] = 1;

        int cx = current % grid_n;
        int cy = current / grid_n;

        int dx[] = {0, 1, 0, -1};
        int dy[] = {-1, 0, 1, 0};

        for (int i = 0; i < 4; i++) {
            int nx = cx + dx[i];
            int ny = cy + dy[i];

            if (nx >= 0 && nx < (int)grid_n && ny >= 0 && ny < (int)grid_m) {
                int nIdx = ny * grid_n + nx;
                if (obstacle_grid[nIdx] == -1 || closed_list[nIdx]) continue;

                int tentative_g = g_cost[current] + 1;
                if (tentative_g < g_cost[nIdx]) {
                    parent[nIdx] = current;
                    g_cost[nIdx] = tentative_g;
                    open_list[nIdx] = 1;
                }
            }
        }
    }

    // Reconstruct Path
    int curr = targetY * grid_n + targetX;
    int* temp_path = (int*)simple_malloc(totalSize * sizeof(int));
    int length = 0;

    if (g_cost[curr] != 999999) {
        while (curr != -1) {
            temp_path[length++] = curr;
            curr = parent[curr];
        }
    }

    // Export formatted path: [length, x0, y0, x1, y1, ...]
    int* out_path = (int*)simple_malloc((length * 2 + 1) * sizeof(int));
    out_path[0] = length;
    for (int i = 0; i < length; i++) {
        int idx = temp_path[length - 1 - i];
        out_path[1 + i * 2] = idx % grid_n;
        out_path[2 + i * 2] = idx / grid_n;
    }

    return out_path;
}


function updateTargetState(newTarget) {
    wasmExports.resetVolatileMemory(); // Clear previous A* arrays, keep map

    let delta = Math.max(Math.abs(newTarget.x - lastKnownTarget.x), 
                         Math.abs(newTarget.y - lastKnownTarget.y));

    if (currentPath.length === 0 || delta > recalculationThreshold) {
        // Target moved significantly or no path exists. Full A* recalculation.
        currentPath = fetchPathFromWasm(npcPos, newTarget);
        lastKnownTarget = Object.assign({}, newTarget);
    } else if (delta > 0 && delta <= recalculationThreshold) {
        // Target moved slightly. Splice the path from the current tail.
        let tail = currentPath.length > 0 ? currentPath[currentPath.length - 1] : npcPos;
        let splice = fetchPathFromWasm(tail, newTarget);
        
        if (splice.length > 0) {
            splice.shift(); // Remove overlapping tail node
            currentPath.push(...splice);
        }
        lastKnownTarget = Object.assign({}, newTarget);
    }
}