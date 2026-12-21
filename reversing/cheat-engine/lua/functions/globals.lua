local json = reloadPackage("lua/json")

dofile("lua/functions/scoped_timer.lua")

function reopenProcess(memrec)
    openProcess(getOpenedProcessID())
end

function pprint(value)
    print(json.encode(value))
end

function prints(s)
    print(s)
    return false
end

function hex(x)
    return string.format("%x", x):upper()
end

function clearConsole()
    GetLuaEngine().MenuItem5.doClick()
end

function currentTablePath()
    return getMainForm().SaveDialog1.Filename
end

function reloadCheatEngineAndTable()
    local cePath = getCheatEngineDir() .. "cheatengine-x86_64.exe"
    local tablePath = currentTablePath()
    shellExecute(cePath, tablePath)
    closeCE()
end

function anyRegisterEquals(value) 
    local values = {
        RAX, RBX, RCX, RDX, RSI, RDI, RBP, RSP,
        R8, R9, R10, R11, R12, R13, R14, R15
    }
    for _, regValue in ipairs(values) do
        if regValue == value then
            return true
        end
    end
    return false
end

function maybe(probability)
    return math.random() < probability
end

function endsWith(str, ending)
    return ending == "" or str:sub(-#ending) == ending
end
