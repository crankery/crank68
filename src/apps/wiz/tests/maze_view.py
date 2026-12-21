"""Reference projection for the W68 character-cell maze."""

INSETS = (0, 3, 4, 5, 6, 7, 8)
STEPS = ((0, 1), (1, 0), (0, -1), (-1, 0))


def render_cells(cells):
    rows = [[' '] * 40 for _ in range(20)]
    previous_left = previous_right = 0
    clip_left, clip_right = 0, 39
    for depth, (left, right, front, flank_left, flank_right) in enumerate(cells):
        near, far = INSETS[depth:depth + 2]
        for wall, prior, col in ((left, previous_left, 8 + near),
                                 (right, previous_right, 31 - near)):
            if wall == 2:
                post(rows, near, col, ':')
            elif depth and bool(wall) != bool(prior):
                post(rows, near, col)
        for row in range(near, far):
            for y in range(row + 2, 19 - row, row + 3):
                if left and rows[y][8 + row] == ' ':
                    rows[y][8 + row] = '.'
                if right and rows[y][31 - row] == ' ':
                    rows[y][31 - row] = '.'
            if left:
                plot_edge(rows, row, 8 + row, '\\')
                plot_edge(rows, 19 - row, 8 + row, '/')
            if right:
                plot_edge(rows, row, 31 - row, '/')
                plot_edge(rows, 19 - row, 31 - row, '\\')
        if not front and flank_left:
            post(rows, far, 8 + far)
            borders(rows, far, clip_left, 8 + far)
            if flank_left != 2:
                wall_texture(rows, far, clip_left, 8 + far, depth)
            clip_left = 8 + far
        if not front and flank_right:
            post(rows, far, 31 - far)
            borders(rows, far, 31 - far, clip_right)
            if flank_right != 2:
                wall_texture(rows, far, 31 - far, clip_right, depth)
            clip_right = 31 - far
        if left:
            clip_left = 8 + far
        if right:
            clip_right = 31 - far
        if front:
            lo = clip_left if flank_left else 8 + far
            hi = clip_right if flank_right else 31 - far
            rectangle(rows, far, clip_left if flank_left else None,
                      clip_right if flank_right else None)
            if front != 2:
                wall_texture(rows, far, lo, hi, depth)
            if front == 2 and far < 9:
                rectangle(rows, far + (2 if far < 7 else 1), bottom=19 - far)
            break
        previous_left, previous_right = left, right
    return [''.join(row) for row in rows]


def wall_texture(rows, inset, left, right, depth):
    spacing = depth + 2
    height = 18 - 2 * inset
    seed = (left + 1) ^ (right + 1)  # The renderer uses one-based columns.
    for x in range(left + spacing // 2, right, spacing):
        seed = (seed >> 1) ^ (0xb8 if seed & 1 else 0)
        y = inset + 1 + (seed & 15) % height
        if rows[y][x] == ' ':
            rows[y][x] = '.'


def rectangle(rows, inset, clip_left=None, clip_right=None, bottom=None):
    lo = 8 + inset if clip_left is None else clip_left
    hi = 31 - inset if clip_right is None else clip_right
    if clip_left is None:
        post(rows, inset, lo, bottom=bottom)
    if clip_right is None:
        post(rows, inset, hi, bottom=bottom)
    borders(rows, inset, lo, hi, bottom)


def post(rows, inset, col, glyph='|', bottom=None):
    if bottom is None:
        bottom = 19 - inset
    for row in range(inset, bottom + 1):
        plot_edge(rows, row, col, glyph)


def plot_edge(rows, row, col, glyph):
    if rows[row][col] != '+':
        rows[row][col] = glyph


def borders(rows, inset, lo, hi, bottom=None):
    if bottom is None:
        bottom = 19 - inset
    border = ('-' if lo == 0 else '+') + '-' * (hi - lo - 1) + ('-' if hi == 39 else '+')
    rows[inset][lo:hi + 1] = rows[bottom][lo:hi + 1] = list(border)


def floor_walls(floor, east, north, heading):
    walls = [floor[(3 - direction) * 120 + east * 6 + north // 4]
             >> (north % 4 * 2) & 3 for direction in range(4)]
    return walls[(heading - 1) % 4], walls[(heading + 1) % 4], walls[heading]


def floor_slice(floor, east, north, heading):
    left, right, front = floor_walls(floor, east, north, heading)
    flank_left = flank_right = 0
    if not left:
        dx, dy = STEPS[(heading - 1) % 4]
        flank_left = floor_walls(floor, (east + dx) % 20, (north + dy) % 20, heading)[2]
    if not right:
        dx, dy = STEPS[(heading + 1) % 4]
        flank_right = floor_walls(floor, (east + dx) % 20, (north + dy) % 20, heading)[2]
    return left, right, front, flank_left, flank_right


def lookahead_cell(floor, east, north, heading):
    dx, dy = STEPS[heading]
    east, north = (east + dx) % 20, (north + dy) % 20
    scene = floor[560 + east * 10 + north // 2] >> (north % 2 * 4) & 15
    scene_class = floor[760 + scene // 2] >> (scene % 2 * 4) & 15
    if scene_class not in (5, 6):
        return floor_slice(floor, east, north, heading)


def map_cells(scenario, east, north, level, heading, depth=2):
    """Read the four wall tables in a SCENARIO.DATA floor record."""
    start = (6 + (level - 1) * 2) * 512
    floor = scenario[start:start + 894]
    dx, dy = STEPS[heading]
    for index in range(depth):
        walls = floor_slice(floor, east, north, heading)
        yield walls
        if walls[2]:
            return
        if index == depth - 1:
            extra = lookahead_cell(floor, east, north, heading)
            if extra:
                yield extra
        east, north = (east + dx) % 20, (north + dy) % 20
