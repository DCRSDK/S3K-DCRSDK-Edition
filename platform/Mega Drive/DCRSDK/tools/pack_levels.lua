-- Run by buildDCRSDK.lua: packs the level layouts that sonic3k.asm asks for as
-- 'DCRSDK/Layout <zone> <act>.pak', for DCRSDK_UnpackLayout in 'DCRSDK/Levels.asm'. The
-- original game does not compress them. Each is made once; delete it to make it again.
--
-- A layout is a run of these, by their first byte n:
--	0	the end
--	1-$7F	the next n bytes
--	$80-$FF	n-$7D bytes from the word after it back, which may run into themselves

local function read(name)
	local file = assert(io.open(name, "rb"))
	local data = file:read("*a")
	file:close()
	return data
end

local function pack(data)
	local size, bytes = #data, {data:byte(1, -1)}

	-- the longest match behind each byte
	local length, back, places = {}, {}, {}
	for i = 1, size do
		local key, best, from = data:sub(i, i + 2), 0, 0
		if #key == 3 then
			for _, j in ipairs(places[key] or {}) do
				local n = 3
				while n < 130 and i + n <= size and bytes[j + n] == bytes[i + n] do
					n = n + 1
				end
				if n >= best then
					best, from = n, i - j
				end
			end
			places[key] = places[key] or {}
			table.insert(places[key], i)
		end
		length[i], back[i] = best, from
	end

	-- the cheapest way from each byte to the end
	local cost, count, copied = {[size + 1] = 0}, {}, {}
	for i = size, 1, -1 do
		cost[i] = math.huge
		for n = 1, math.min(127, size + 1 - i) do
			if 1 + n + cost[i + n] < cost[i] then
				cost[i], count[i], copied[i] = 1 + n + cost[i + n], n, false
			end
		end
		for n = 3, length[i] do
			if 3 + cost[i + n] < cost[i] then
				cost[i], count[i], copied[i] = 3 + cost[i + n], n, true
			end
		end
	end

	local out, i = {}, 1
	while i <= size do
		local n = count[i]
		if copied[i] then
			table.insert(out, string.char(n + 0x7D, math.floor(back[i] / 256), back[i] % 256))
		else
			table.insert(out, string.char(n) .. data:sub(i, i + n - 1))
		end
		i = i + n
	end
	table.insert(out, "\0")
	return table.concat(out)
end

local function unpack_layout(data)
	local out, i = {}, 1
	while data:byte(i) ~= 0 do
		local n = data:byte(i)
		if n < 0x80 then
			for j = i + 1, i + n do
				table.insert(out, data:sub(j, j))
			end
			i = i + 1 + n
		else
			local back = data:byte(i + 1) * 256 + data:byte(i + 2)
			for _ = 1, n - 0x7D do
				table.insert(out, out[#out + 1 - back])
			end
			i = i + 3
		end
	end
	return table.concat(out)
end

for zone, act in read("sonic3k.asm"):gmatch('"DCRSDK/Layout (%w+) (%d)%.pak"') do
	local name = "DCRSDK/Layout " .. zone .. " " .. act .. ".pak"
	local file = io.open(name, "rb")
	if file then
		file:close()
	else
		print("Packing layout '" .. zone .. " " .. act .. "'...")
		local data = read("Levels/" .. zone .. "/Layout/" .. act .. ".bin")
		local packed = pack(data)
		assert(#data <= 0x1000 and unpack_layout(packed) == data, name)
		file = assert(io.open(name, "wb"))
		file:write(packed)
		file:close()
	end
end
