using System.Collections.Concurrent;
using System.Security.Cryptography.X509Certificates;

namespace ospf
{
    public static class Constants
    {
        public static readonly int MaxSequenceNumber = 1000000;
        public static readonly int HelloIntervalSeconds = 5;
        public static readonly int LsaFloodIntervalSeconds = 10;
        public static readonly int pollingIntervalMs = 250;
        public static readonly int NeighborAbsenceThresholdSeconds = 15;
        public static readonly int CostChangeThresholdMs = 50;
    }

    public enum PacketType
    {
        Hello = 0,
        Lsa = 1
    }
    public enum CLIMode
    {
        Base = 0,
        Router = 1,
        Link = 2
    }


    abstract class Packet(string source, PacketType type)
    {
        public DateTime Timestamp = DateTime.UtcNow;
        public string Source = source;
        public PacketType Type = type;
    }

    class HelloPacket(string source) : Packet(source, PacketType.Hello)
    {

    }

    class LsaPacket(string origin, int sequenceNumber, Dictionary<string, int> links)
    : Packet(origin, PacketType.Lsa)
    {
        public string Origin = origin;
        public int SequenceNumber = sequenceNumber;
        public Dictionary<string, int> Links = links;
    }

    class Program
    {
        static (string name, int port) parse(string arg)
        {
            return arg.Split(':') switch
            {
                var arr when arr.Length == 2 && int.TryParse(arr[1], out int p) => (arr[0], p),
                _ => throw new Exception("Invalid link format. Use 'link RouterName:Port'")
            };
        }
        static void Main()
        {
            Network net = new();
            new Thread(net.Monitor).Start();

            net.AddRouter("A");
            net.AddRouter("B");
            net.AddRouter("C");
            net.AddRouter("D");
            net.AddRouter("E");

            net.AddLink("A", 1, "B", 1, 100);
            net.AddLink("A", 2, "C", 1, 100);
            net.AddLink("B", 2, "C", 2, 500);
            net.AddLink("D", 1, "E", 1, 200);

            CLIMode mode = CLIMode.Base;
            string? routerName = null;

            while (true)
            {
                switch (mode)
                {
                    case CLIMode.Base:
                        Console.Write(">");
                        break;
                    case CLIMode.Router:
                        Console.Write($"{routerName}>");
                        break;
                    case CLIMode.Link:
                        Console.Write("link>");
                        break;
                }

                var t = net;
                string[] inputArgs = Console.ReadLine()!.Split(' ');

                if (inputArgs[0] == "help")
                {
                    string help = File.ReadAllText($"{Directory.GetParent(Environment.CurrentDirectory)!.Parent!.Parent!.FullName}/help.txt");
                    Console.WriteLine(help);
                }
                else if (mode == CLIMode.Base)
                {
                    if (inputArgs[0] == "conf")
                    {
                        if (net.routers.All(r => r.Name != inputArgs[1]))
                        {
                            //Console.WriteLine($"Router with the name {inputArgs[1]} not found");
                            net.AddRouter(inputArgs[1]);
                        }
                        mode = CLIMode.Router;
                        routerName = inputArgs[1];
                    }
                    else if (inputArgs[0] == "link")
                    {
                        mode = CLIMode.Link;                        
                    }
                    else if (inputArgs[0] == "show" && inputArgs[1] == "routers")
                    {
                        Console.WriteLine("Name | Status");
                        Console.WriteLine(new string('-', 20));
                        foreach (var r in net.routers)
                        {
                            Console.WriteLine($"{r.Name,-4} | {(r.Disabled ? "Disabled" : "Active")}");
                        }
                    }
                    else if (inputArgs[0] == "show" && inputArgs[1] == "links")
                    {
                        Console.WriteLine("Router1 | Port1 | Router2 | Port2 | Cost");
                        Console.WriteLine(new string('-', 50));
                        foreach (var l in net.links)
                        {
                            Console.WriteLine($"{l.r1.Name,-7} | {l.port1,-5} | {l.r2.Name,-7} | {l.port2,-5} | {l.costMs}");
                        }
                    }
                    else if (inputArgs[0] == "quit" || inputArgs[0] == "exit")
                    {
                        net.routers.ForEach(r => r.Disabled = true);
                        break;
                    }
                    else
                    {
                        Console.WriteLine("Unrecognized command. Type 'help' for a list of commands");
                    }
                }
                else if (mode == CLIMode.Router)
                {
                    Router router = net.routers.Find(r => r.Name == routerName)!;
                    if (inputArgs[0] == "show" && inputArgs[1] == "neighbors")
                    {
                        Console.WriteLine("name | last seen            | link cost");
                        Console.WriteLine(new string('-', 40));
                        foreach (var n in router.Neighbors)
                        {
                            Console.WriteLine($"{n.Key,-4} | {n.Value.lastSeen} | {n.Value.linkCost}");
                        }
                    }
                    else if (inputArgs[0] == "show" && inputArgs[1] == "routes")
                    {
                        Console.WriteLine("name | next hop | total cost");
                        Console.WriteLine(new string('-', 30));
                        foreach (var n in router.Routes)
                        {
                            Console.WriteLine($"{n.Key,-4} | {n.Value.nextHop,-8} | {n.Value.totalCostMs}");
                        }
                    }
                    else if (inputArgs[0] == "show" && inputArgs[1] == "logs")
                    {
                        foreach (string l in router.Logs)
                        {
                            Console.WriteLine(l);
                        }
                    }
                    else if (inputArgs[0] == "shutdown")
                    {
                        Console.WriteLine($"Shutting down router {routerName}");
                        router.Disabled = true;
                        router.Logs.Add("Router shut down");
                    }
                    else if (inputArgs[0] == "no" && inputArgs[1] == "shutdown")
                    {
                        Console.WriteLine($"Starting up router {routerName}");
                        router.Disabled = false;
                        new Thread(router.Run).Start();
                        router.Logs.Add("Router started up");
                    }
                    else if (inputArgs[0] == "delete")
                    {
                        Console.WriteLine($"Deleting router {routerName}");
                        net.RemoveRouter(router.Name);
                        mode = CLIMode.Base;
                        routerName = null;
                    }
                    else if (inputArgs[0] == "exit")
                    {
                        mode = CLIMode.Base;
                        routerName = null;
                    }
                    else
                    {
                        Console.WriteLine("Unrecognized command. Type 'help' for a list of commands");
                    }
                }
                else if (mode == CLIMode.Link)
                {
                    if (inputArgs[0] == "add")
                    {
                        var (name1, port1) = parse(inputArgs[1]);
                        var (name2, port2) = parse(inputArgs[2]);
                        net.AddLink(name1, port1, name2, port2, int.Parse(inputArgs[3]));
                    }
                    else if (inputArgs[0] == "delete")
                    {
                        var (name1, port1) = parse(inputArgs[1]);
                        net.RemoveLink(name1, port1);
                    }
                    else if (inputArgs[0] == "change")
                    {
                        var (name1, port1) = parse(inputArgs[1]);
                        net.ChangeLinkCost(name1, port1, int.Parse(inputArgs[2]));
                    }
                    else if (inputArgs[0] == "exit")
                    {
                        mode = CLIMode.Base;
                    }

                }
            }            
        }
    }
}

